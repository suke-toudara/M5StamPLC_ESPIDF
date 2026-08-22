#include "m5stamplc_ina226.h"
#include "m5stamplc_i2c.h"
#include "esp_log.h"
#include <math.h>

static const char *TAG = "m5stamplc_ina226";

#define INA226_ADDR 0x40

#define REG_CONFIG      0x00
#define REG_BUSVOLTAGE  0x02
#define REG_CURRENT     0x04
#define REG_CALIBRATION 0x05

/* Config register fields: [AVG(3) | VBUSCT(3) | VSHCT(3) | MODE(3)] */
#define AVG_16              0x02
#define CONV_TIME_1100US    0x04
#define MODE_SHUNT_BUS_CONT 0x07

#define SHUNT_RES_OHM        0.01f
#define MAX_EXPECTED_CURRENT 2.0f

static i2c_master_dev_handle_t s_dev = NULL;
static float s_current_lsb           = 0.0f;

static esp_err_t write_reg16(uint8_t reg, uint16_t val)
{
    uint8_t buf[2] = {(uint8_t)(val >> 8), (uint8_t)val};
    return m5stamplc_i2c_write_regs(s_dev, reg, buf, sizeof(buf));
}

static int16_t read_reg16(uint8_t reg)
{
    uint8_t buf[2] = {0};
    m5stamplc_i2c_read_regs(s_dev, reg, buf, sizeof(buf));
    return (int16_t)((buf[0] << 8) | buf[1]);
}

esp_err_t m5stamplc_ina226_init(void)
{
    esp_err_t err = m5stamplc_i2c_add_device(INA226_ADDR, 400000, &s_dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "add_device failed: %s", esp_err_to_name(err));
        return err;
    }

    /* Presence check: config register is non-zero after reset */
    uint16_t cfg_before = (uint16_t)read_reg16(REG_CONFIG);
    if (cfg_before == 0) {
        ESP_LOGE(TAG, "INA226 not responding");
        return ESP_ERR_NOT_FOUND;
    }

    /* Averaging x16, bus/shunt conversion time 1.1ms, continuous shunt+bus mode */
    uint16_t config = (AVG_16 << 9) | (CONV_TIME_1100US << 6) | (CONV_TIME_1100US << 3) | MODE_SHUNT_BUS_CONT;
    write_reg16(REG_CONFIG, config);

    /* Calibration for 0.01 ohm shunt, 2.0A max expected current (same as reference firmware) */
    float min_lsb  = MAX_EXPECTED_CURRENT / 32767.0f;
    s_current_lsb  = ceilf(min_lsb * 100000000.0f) / 100000000.0f;
    s_current_lsb  = ceilf(s_current_lsb / 0.0001f) * 0.0001f;

    uint16_t calibration = (uint16_t)(0.00512f / (s_current_lsb * SHUNT_RES_OHM));
    write_reg16(REG_CALIBRATION, calibration);

    return ESP_OK;
}

float m5stamplc_ina226_get_bus_voltage(void)
{
    if (s_dev == NULL) {
        return 0.0f;
    }
    return read_reg16(REG_BUSVOLTAGE) * 0.00125f; /* LSB = 1.25mV */
}

float m5stamplc_ina226_get_shunt_current(void)
{
    if (s_dev == NULL) {
        return 0.0f;
    }
    return read_reg16(REG_CURRENT) * s_current_lsb;
}
