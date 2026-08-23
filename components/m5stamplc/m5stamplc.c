#include "m5stamplc.h"
#include "m5stamplc_i2c.h"
#include "m5stamplc_ioe_a.h"
#include "m5stamplc_ioe_b.h"
#include "m5stamplc_lm75b.h"
#include "m5stamplc_ina226.h"
#include "m5stamplc_rx8130.h"
#include "m5stamplc_buzzer.h"
#include "m5stamplc_can.h"
#include "m5stamplc_modbus.h"
#include "m5stamplc_button.h"
#include "esp_log.h"

static const char *TAG        = "m5stamplc";
static bool s_begun           = false;

esp_err_t m5stamplc_begin(const m5stamplc_config_t *config)
{
    if (s_begun) {
        return ESP_ERR_INVALID_STATE;
    }

    m5stamplc_config_t cfg = config ? *config : M5STAMPLC_CONFIG_DEFAULT();

    esp_err_t err = m5stamplc_i2c_bus_init();
    if (err != ESP_OK) {
        return err;
    }

    if (m5stamplc_ioe_a_init() != ESP_OK) {
        ESP_LOGE(TAG, "IO Expander A (status light/backlight/buttons) init failed");
    }
    m5stamplc_button_init();

    if (m5stamplc_ioe_b_init() != ESP_OK) {
        ESP_LOGE(TAG, "IO Expander B (PLC relay/input) init failed");
    }

    if (m5stamplc_lm75b_init() != ESP_OK) {
        ESP_LOGE(TAG, "LM75B (temperature) init failed");
    }

    if (m5stamplc_ina226_init() != ESP_OK) {
        ESP_LOGE(TAG, "INA226 (power monitor) init failed");
    }

    if (m5stamplc_rx8130_init() != ESP_OK) {
        ESP_LOGE(TAG, "RX8130 (RTC) init failed");
    }

    if (m5stamplc_buzzer_init() != ESP_OK) {
        ESP_LOGE(TAG, "Buzzer (LEDC) init failed");
    }

    if (cfg.enable_can) {
        if (m5stamplc_can_init(cfg.can_baudrate) != ESP_OK) {
            ESP_LOGE(TAG, "CAN (TWAI) init failed");
        }
    }

    if (cfg.enable_modbus_slave) {
        if (m5stamplc_modbus_init(cfg.modbus_slave_id, cfg.modbus_baudrate) != ESP_OK) {
            ESP_LOGE(TAG, "Modbus RTU slave init failed");
        }
    }

    s_begun = true;
    return ESP_OK;
}

void m5stamplc_update(void)
{
    m5stamplc_button_update();
}

/* -------------------------------------------------------------------------- */
/*                              ステータスライト / LCD                        */
/* -------------------------------------------------------------------------- */
void m5stamplc_set_status_light(uint8_t r, uint8_t g, uint8_t b)
{
    m5stamplc_ioe_a_set_status_light(r, g, b);
}

void m5stamplc_set_backlight(bool on)
{
    m5stamplc_ioe_a_set_backlight(on);
}

/* -------------------------------------------------------------------------- */
/*                                  PLC I/O                                   */
/* -------------------------------------------------------------------------- */
bool m5stamplc_read_plc_input(uint8_t channel)
{
    return m5stamplc_ioe_b_read_input(channel);
}

bool m5stamplc_read_plc_relay(uint8_t channel)
{
    return m5stamplc_ioe_b_read_relay(channel);
}

void m5stamplc_write_plc_relay(uint8_t channel, bool state)
{
    m5stamplc_ioe_b_write_relay(channel, state);
}

void m5stamplc_write_plc_all_relay(uint8_t relay_state)
{
    m5stamplc_ioe_b_write_all_relay(relay_state);
}

/* -------------------------------------------------------------------------- */
/*                                    RTC                                    */
/* -------------------------------------------------------------------------- */
void m5stamplc_get_rtc_time(struct tm *time)
{
    m5stamplc_rx8130_get_time(time);
}

void m5stamplc_set_rtc_time(const struct tm *time)
{
    m5stamplc_rx8130_set_time(time);
}

/* -------------------------------------------------------------------------- */
/*                             センサー (温度/電源)                           */
/* -------------------------------------------------------------------------- */
float m5stamplc_get_temp(void)
{
    return m5stamplc_lm75b_get_temp();
}

float m5stamplc_get_power_voltage(void)
{
    return m5stamplc_ina226_get_bus_voltage();
}

float m5stamplc_get_io_socket_output_current(void)
{
    return m5stamplc_ina226_get_shunt_current();
}

/* -------------------------------------------------------------------------- */
/*                                   ブザー                                   */
/* -------------------------------------------------------------------------- */
void m5stamplc_tone(uint32_t frequency, uint32_t duration_ms)
{
    m5stamplc_buzzer_tone(frequency, duration_ms);
}

void m5stamplc_no_tone(void)
{
    m5stamplc_buzzer_no_tone();
}

/* -------------------------------------------------------------------------- */
/*                                   ボタン                                   */
/* -------------------------------------------------------------------------- */
bool m5stamplc_btn_is_pressed(m5stamplc_btn_t btn)
{
    return m5stamplc_button_is_pressed(btn);
}

bool m5stamplc_btn_was_pressed(m5stamplc_btn_t btn)
{
    return m5stamplc_button_was_pressed(btn);
}

bool m5stamplc_btn_was_released(m5stamplc_btn_t btn)
{
    return m5stamplc_button_was_released(btn);
}
