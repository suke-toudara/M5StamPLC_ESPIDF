#include "m5stamplc_ioe_b.h"
#include "m5stamplc_i2c.h"
#include "esp_log.h"

static const char *TAG = "m5stamplc_ioe_b";

#define AW9523_ADDR 0x59

/* AW9523 register map (https://cdn-shop.adafruit.com/product-files/4886/AW9523+English+Datasheet.pdf) */
#define REG_CHIPID       0x10
#define REG_INPUT0       0x00 /* +1 = INPUT1 */
#define REG_OUTPUT0      0x02 /* +1 = OUTPUT1 */
#define REG_CONFIG0      0x04 /* +1 = CONFIG1, bit=0:output bit=1:input */
#define REG_INTENABLE0   0x06 /* +1 = INTENABLE1, bit=1:irq disabled */
#define REG_GCR          0x11 /* bit4: 1=push-pull, 0=open-drain (port0) */
#define REG_LEDMODE0     0x12 /* +1 = LEDMODE1, bit=1:GPIO mode, bit=0:const-current LED */
#define REG_SOFTRESET    0x7F

static const uint8_t s_in_pins[8]  = {4, 5, 6, 7, 12, 13, 14, 15};
static const uint8_t s_out_pins[4] = {0, 1, 2, 3};

static i2c_master_dev_handle_t s_dev = NULL;

static inline uint8_t reg_for_pin(uint8_t base_reg, uint8_t pin)
{
    return base_reg + (pin / 8);
}

static void pin_mode_output(uint8_t pin)
{
    m5stamplc_i2c_bit_off(s_dev, reg_for_pin(REG_CONFIG0, pin), 1u << (pin % 8));
    m5stamplc_i2c_bit_on(s_dev, reg_for_pin(REG_LEDMODE0, pin), 1u << (pin % 8));
}

static void pin_mode_input(uint8_t pin)
{
    m5stamplc_i2c_bit_on(s_dev, reg_for_pin(REG_CONFIG0, pin), 1u << (pin % 8));
    m5stamplc_i2c_bit_on(s_dev, reg_for_pin(REG_LEDMODE0, pin), 1u << (pin % 8));
}

static void pin_write(uint8_t pin, bool level)
{
    uint8_t reg = reg_for_pin(REG_OUTPUT0, pin);
    if (level) {
        m5stamplc_i2c_bit_on(s_dev, reg, 1u << (pin % 8));
    } else {
        m5stamplc_i2c_bit_off(s_dev, reg, 1u << (pin % 8));
    }
}

static bool pin_read(uint8_t pin)
{
    uint8_t reg = reg_for_pin(REG_INPUT0, pin);
    uint8_t val = 0;
    if (m5stamplc_i2c_read_reg8(s_dev, reg, &val) != ESP_OK) {
        return false;
    }
    return (val & (1u << (pin % 8))) != 0;
}

esp_err_t m5stamplc_ioe_b_init(void)
{
    esp_err_t err = m5stamplc_i2c_add_device(AW9523_ADDR, 400000, &s_dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "add_device failed: %s", esp_err_to_name(err));
        return err;
    }

    uint8_t id = 0;
    if (m5stamplc_i2c_read_reg8(s_dev, REG_CHIPID, &id) != ESP_OK || id != 0x23) {
        ESP_LOGE(TAG, "AW9523 not responding (id=0x%02X)", id);
        return ESP_ERR_NOT_FOUND;
    }

    /* All pins input by default, port0 push-pull, interrupts disabled */
    m5stamplc_i2c_write_reg8(s_dev, REG_CONFIG0, 0xFF);
    m5stamplc_i2c_write_reg8(s_dev, REG_CONFIG0 + 1, 0xFF);
    m5stamplc_i2c_bit_on(s_dev, REG_GCR, 1u << 4); /* push-pull */
    m5stamplc_i2c_write_reg8(s_dev, REG_INTENABLE0, 0xFF);
    m5stamplc_i2c_write_reg8(s_dev, REG_INTENABLE0 + 1, 0xFF);

    /* Relay outputs, default OFF */
    for (int i = 0; i < 4; i++) {
        pin_mode_output(s_out_pins[i]);
        pin_write(s_out_pins[i], false);
    }

    /* PLC digital inputs */
    for (int i = 0; i < 8; i++) {
        pin_mode_input(s_in_pins[i]);
    }

    return ESP_OK;
}

bool m5stamplc_ioe_b_read_input(uint8_t channel)
{
    if (s_dev == NULL || channel >= 8) {
        return false;
    }
    return pin_read(s_in_pins[channel]);
}

bool m5stamplc_ioe_b_read_relay(uint8_t channel)
{
    if (s_dev == NULL || channel >= 4) {
        return false;
    }
    return pin_read(s_out_pins[channel]);
}

void m5stamplc_ioe_b_write_relay(uint8_t channel, bool state)
{
    if (s_dev == NULL || channel >= 4) {
        return;
    }
    pin_write(s_out_pins[channel], state);
}

void m5stamplc_ioe_b_write_all_relay(uint8_t relay_state)
{
    if (s_dev == NULL) {
        return;
    }
    for (int i = 0; i < 4; i++) {
        pin_write(s_out_pins[i], (relay_state & (1u << i)) != 0);
    }
}
