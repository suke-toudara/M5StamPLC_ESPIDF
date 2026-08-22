#include "m5stamplc_i2c.h"
#include "m5stamplc_pins.h"
#include "esp_log.h"

static const char *TAG = "m5stamplc_i2c";

#define I2C_XFER_TIMEOUT_MS 100

static i2c_master_bus_handle_t s_bus = NULL;

esp_err_t m5stamplc_i2c_bus_init(void)
{
    if (s_bus != NULL) {
        return ESP_OK;
    }

    i2c_master_bus_config_t bus_cfg = {
        .i2c_port                     = I2C_NUM_0,
        .sda_io_num                   = M5STAMPLC_PIN_I2C_SDA,
        .scl_io_num                   = M5STAMPLC_PIN_I2C_SCL,
        .clk_source                   = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt            = 7,
        .flags.enable_internal_pullup = true,
    };

    esp_err_t err = i2c_new_master_bus(&bus_cfg, &s_bus);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "i2c_new_master_bus failed: %s", esp_err_to_name(err));
        s_bus = NULL;
    }
    return err;
}

esp_err_t m5stamplc_i2c_add_device(uint8_t addr, uint32_t freq_hz, i2c_master_dev_handle_t *out_handle)
{
    if (s_bus == NULL) {
        esp_err_t err = m5stamplc_i2c_bus_init();
        if (err != ESP_OK) {
            return err;
        }
    }

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address  = addr,
        .scl_speed_hz     = freq_hz,
    };

    return i2c_master_bus_add_device(s_bus, &dev_cfg, out_handle);
}

esp_err_t m5stamplc_i2c_write_reg8(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t val)
{
    uint8_t buf[2] = {reg, val};
    return i2c_master_transmit(dev, buf, sizeof(buf), I2C_XFER_TIMEOUT_MS);
}

esp_err_t m5stamplc_i2c_read_reg8(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t *val)
{
    return i2c_master_transmit_receive(dev, &reg, 1, val, 1, I2C_XFER_TIMEOUT_MS);
}

esp_err_t m5stamplc_i2c_read_regs(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t *buf, size_t len)
{
    return i2c_master_transmit_receive(dev, &reg, 1, buf, len, I2C_XFER_TIMEOUT_MS);
}

esp_err_t m5stamplc_i2c_write_regs(i2c_master_dev_handle_t dev, uint8_t reg, const uint8_t *buf, size_t len)
{
    if (len > 31) {
        return ESP_ERR_INVALID_ARG; /* 送信バッファ (reg + 32byte) の簡易上限 */
    }
    uint8_t tx[32];
    tx[0] = reg;
    for (size_t i = 0; i < len; i++) {
        tx[1 + i] = buf[i];
    }
    return i2c_master_transmit(dev, tx, len + 1, I2C_XFER_TIMEOUT_MS);
}

esp_err_t m5stamplc_i2c_bit_on(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t mask)
{
    uint8_t val;
    esp_err_t err = m5stamplc_i2c_read_reg8(dev, reg, &val);
    if (err != ESP_OK) {
        return err;
    }
    val |= mask;
    return m5stamplc_i2c_write_reg8(dev, reg, val);
}

esp_err_t m5stamplc_i2c_bit_off(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t mask)
{
    uint8_t val;
    esp_err_t err = m5stamplc_i2c_read_reg8(dev, reg, &val);
    if (err != ESP_OK) {
        return err;
    }
    val &= (uint8_t)~mask;
    return m5stamplc_i2c_write_reg8(dev, reg, val);
}
