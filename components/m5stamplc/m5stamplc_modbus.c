/*
 * m5stamplc_modbus.c (private)
 *
 * Modbus RTU スレーブ (RS485, UART1半二重, espressif/esp-modbus)。
 * レジスタの実体はこのファイル内に static に保持し、mbcontroller が
 * ポーリングするたびに m5stamplc の公開 API (m5stamplc_read_plc_input() 等)
 * から最新値を取り込む。Arduino 版 M5StamPLC.cpp の modbus_slave_init() と
 * 同じレジスタマップ・同じ ESP-IDF mbcontroller API をそのまま踏襲している。
 */
#include "m5stamplc_modbus.h"
#include "m5stamplc.h"
#include "m5stamplc_pins.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "mbcontroller.h"
#include <stddef.h>
#include <string.h>

static const char *TAG = "m5stamplc_modbus";

#define MB_PAR_INFO_GET_TOUT_MS 10
#define MB_READ_MASK  (MB_EVENT_INPUT_REG_RD | MB_EVENT_HOLDING_REG_RD | MB_EVENT_DISCRETE_RD | MB_EVENT_COILS_RD)
#define MB_WRITE_MASK (MB_EVENT_HOLDING_REG_WR | MB_EVENT_COILS_WR)
#define MB_READ_WRITE_MASK (MB_READ_MASK | MB_WRITE_MASK)

#define INPUT_OFFSET(field) ((uint16_t)(offsetof(input_reg_params_t, field) >> 1))

#pragma pack(push, 1)
typedef struct {
    uint16_t input_data0;
    uint16_t input_data1;
    uint16_t input_data2;
    uint16_t input_data3;
    uint16_t input_data4;
    uint16_t input_data5;
    uint16_t input_data6;
    uint16_t input_data7;

    uint16_t input_temp_0;
    uint16_t input_temp_1;

    uint16_t input_voltage_0;
    uint16_t input_voltage_1;

    uint16_t input_current_0;
    uint16_t input_current_1;
} input_reg_params_t;

typedef struct {
    uint8_t coils_port0; /* bit0-3: PLC relay ch0-3 */
    uint8_t coils_port1; /* 未使用 */
} coil_reg_params_t;
#pragma pack(pop)

static input_reg_params_t s_input_regs = {0};
static coil_reg_params_t s_coil_regs   = {0};

static void float_to_regs(float value, uint16_t *hi, uint16_t *lo)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    *hi = (uint16_t)(bits >> 16);
    *lo = (uint16_t)(bits & 0xFFFF);
}

static void update_plc_inputs(void)
{
    s_input_regs.input_data0 = m5stamplc_read_plc_input(0);
    s_input_regs.input_data1 = m5stamplc_read_plc_input(1);
    s_input_regs.input_data2 = m5stamplc_read_plc_input(2);
    s_input_regs.input_data3 = m5stamplc_read_plc_input(3);
    s_input_regs.input_data4 = m5stamplc_read_plc_input(4);
    s_input_regs.input_data5 = m5stamplc_read_plc_input(5);
    s_input_regs.input_data6 = m5stamplc_read_plc_input(6);
    s_input_regs.input_data7 = m5stamplc_read_plc_input(7);
}

static void update_temp(void)
{
    float_to_regs(m5stamplc_get_temp(), &s_input_regs.input_temp_0, &s_input_regs.input_temp_1);
}

static void update_voltage(void)
{
    float_to_regs(m5stamplc_get_power_voltage(), &s_input_regs.input_voltage_0, &s_input_regs.input_voltage_1);
}

static void update_current(void)
{
    float_to_regs(m5stamplc_get_io_socket_output_current(), &s_input_regs.input_current_0,
                  &s_input_regs.input_current_1);
}

static void update_coils(void)
{
    m5stamplc_write_plc_all_relay(s_coil_regs.coils_port0);
}

static void modbus_daemon(void *arg)
{
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(2000));

    mb_param_info_t reg_info;

    while (1) {
        (void)mbc_slave_check_event((mb_event_group_t)MB_READ_WRITE_MASK);
        ESP_ERROR_CHECK_WITHOUT_ABORT(mbc_slave_get_param_info(&reg_info, MB_PAR_INFO_GET_TOUT_MS));

        if (reg_info.type & (MB_EVENT_HOLDING_REG_WR | MB_EVENT_HOLDING_REG_RD)) {
            /* holding registers 未使用 */
        } else if (reg_info.type & MB_EVENT_INPUT_REG_RD) {
            if (reg_info.address == (uint8_t *)&s_input_regs.input_temp_0) {
                update_temp();
            } else if (reg_info.address == (uint8_t *)&s_input_regs.input_voltage_0) {
                update_voltage();
            } else if (reg_info.address == (uint8_t *)&s_input_regs.input_current_0) {
                update_current();
            } else {
                update_plc_inputs();
            }
        } else if (reg_info.type & MB_EVENT_DISCRETE_RD) {
            /* discrete inputs 未使用 */
        } else if (reg_info.type & (MB_EVENT_COILS_RD | MB_EVENT_COILS_WR)) {
            update_coils();
        }
    }
}

esp_err_t m5stamplc_modbus_init(uint8_t slave_id, uint32_t baudrate)
{
    void *mbc_slave_handle = NULL;
    esp_err_t err          = mbc_slave_init(MB_PORT_SERIAL_SLAVE, &mbc_slave_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "mbc_slave_init failed: %s", esp_err_to_name(err));
        return err;
    }

    mb_communication_info_t comm_info = {
        .mode       = MB_MODE_RTU,
        .slave_addr = slave_id,
        .port       = UART_NUM_1,
        .baudrate   = baudrate,
        .parity     = MB_PARITY_NONE,
    };
    err = mbc_slave_setup((void *)&comm_info);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "mbc_slave_setup failed: %s", esp_err_to_name(err));
        return err;
    }

    mb_register_area_descriptor_t reg_area;

    /* Inputs: PLC 入力 x8 (1 register each) */
    reg_area.type         = MB_PARAM_INPUT;
    reg_area.start_offset = INPUT_OFFSET(input_data0);
    reg_area.address      = (void *)&s_input_regs.input_data0;
    reg_area.size         = 16; /* 8 registers = 16 bytes */
    err                   = mbc_slave_set_descriptor(reg_area);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "set_descriptor(input_data) failed: %s", esp_err_to_name(err));
        return err;
    }

    /* Inputs: 温度 (FLOAT32) */
    reg_area.start_offset = INPUT_OFFSET(input_temp_0);
    reg_area.address      = (void *)&s_input_regs.input_temp_0;
    reg_area.size         = 4;
    err                   = mbc_slave_set_descriptor(reg_area);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "set_descriptor(input_temp) failed: %s", esp_err_to_name(err));
        return err;
    }

    /* Inputs: 電源バス電圧 (FLOAT32) */
    reg_area.start_offset = INPUT_OFFSET(input_voltage_0);
    reg_area.address      = (void *)&s_input_regs.input_voltage_0;
    reg_area.size         = 4;
    err                   = mbc_slave_set_descriptor(reg_area);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "set_descriptor(input_voltage) failed: %s", esp_err_to_name(err));
        return err;
    }

    /* Inputs: IO ソケット電流 (FLOAT32) */
    reg_area.start_offset = INPUT_OFFSET(input_current_0);
    reg_area.address      = (void *)&s_input_regs.input_current_0;
    reg_area.size         = 4;
    err                   = mbc_slave_set_descriptor(reg_area);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "set_descriptor(input_current) failed: %s", esp_err_to_name(err));
        return err;
    }

    /* Coils: リレー ch0-3 (Read/Write) */
    reg_area.type         = MB_PARAM_COIL;
    reg_area.start_offset = 0;
    reg_area.address      = (void *)&s_coil_regs;
    reg_area.size         = sizeof(s_coil_regs);
    err                   = mbc_slave_set_descriptor(reg_area);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "set_descriptor(coils) failed: %s", esp_err_to_name(err));
        return err;
    }

    err = mbc_slave_start();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "mbc_slave_start failed: %s", esp_err_to_name(err));
        return err;
    }

    /* RS485 半二重ピン設定 (mbc_slave_setup が UART1 ドライバを構築済み) */
    err = uart_set_pin(UART_NUM_1, M5STAMPLC_PIN_485_TX, M5STAMPLC_PIN_485_RX, M5STAMPLC_PIN_485_DIR,
                        UART_PIN_NO_CHANGE);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "uart_set_pin failed: %s", esp_err_to_name(err));
        return err;
    }

    err = uart_set_mode(UART_NUM_1, UART_MODE_RS485_HALF_DUPLEX);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "uart_set_mode failed: %s", esp_err_to_name(err));
        return err;
    }

    if (xTaskCreate(modbus_daemon, "m5stamplc_mb", 4096, NULL, 5, NULL) != pdPASS) {
        ESP_LOGE(TAG, "xTaskCreate(modbus_daemon) failed");
        return ESP_ERR_NO_MEM;
    }

    return ESP_OK;
}
