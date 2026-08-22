#include "m5stamplc_lm75b.h"
#include "m5stamplc_i2c.h"
#include "esp_log.h"

static const char *TAG = "m5stamplc_lm75b";

#define LM75B_ADDR    0x48
#define REG_TEMP      0x00

static i2c_master_dev_handle_t s_dev = NULL;

esp_err_t m5stamplc_lm75b_init(void)
{
    esp_err_t err = m5stamplc_i2c_add_device(LM75B_ADDR, 400000, &s_dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "add_device failed: %s", esp_err_to_name(err));
        return err;
    }

    /* LM75B has no WHO_AM_I register; a successful register read confirms presence */
    uint8_t buf[2];
    if (m5stamplc_i2c_read_regs(s_dev, REG_TEMP, buf, sizeof(buf)) != ESP_OK) {
        ESP_LOGE(TAG, "LM75B not responding");
        return ESP_ERR_NOT_FOUND;
    }
    return ESP_OK;
}

float m5stamplc_lm75b_get_temp(void)
{
    if (s_dev == NULL) {
        return 0.0f;
    }

    uint8_t buf[2];
    if (m5stamplc_i2c_read_regs(s_dev, REG_TEMP, buf, sizeof(buf)) != ESP_OK) {
        return 0.0f;
    }

    /* 11-bit signed value, left-justified in a 16-bit register, LSB = 0.125 degC */
    int16_t raw   = (int16_t)((buf[0] << 8) | buf[1]);
    int16_t value = raw >> 5;
    if (value & (1 << 10)) {
        value |= 0xFC00; /* sign-extend */
    }
    return value * 0.125f;
}
