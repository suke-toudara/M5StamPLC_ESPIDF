#include "m5stamplc_ioe_a.h"
#include "m5stamplc_i2c.h"
#include "esp_log.h"

static const char *TAG = "m5stamplc_ioe_a";

#define PI4IOE_ADDR 0x43

/* PI4IOE5V6408 register map (https://www.diodes.com/assets/Datasheets/PI4IOE5V6408.pdf) */
#define REG_DEVICE_ID 0x01
#define REG_IO_DIR    0x03 /* 0=input, 1=output */
#define REG_OUT_STATE 0x05 /* output value */
#define REG_HIGH_Z    0x07 /* 1=output driver disabled (Hi-Z) */
#define REG_PULL_EN   0x0B /* 1=pull resistor enabled */
#define REG_PULL_SEL  0x0D /* 0=pull-down, 1=pull-up */
#define REG_IN_STATE  0x0F /* input value */
#define REG_INT_MASK  0x11 /* 1=interrupt disabled per pin */
#define REG_INT_STAT  0x13 /* read to clear interrupt flags */

/* Pin assignment on the M5StamPLC mainboard */
#define PIN_BTN_A    2
#define PIN_BTN_B    1
#define PIN_BTN_C    0
#define PIN_LIGHT_B  4
#define PIN_LIGHT_G  5
#define PIN_LIGHT_R  6
#define PIN_BACKLIGHT 7

static i2c_master_dev_handle_t s_dev = NULL;

static inline esp_err_t set_direction(uint8_t pin, bool output)
{
    return output ? m5stamplc_i2c_bit_on(s_dev, REG_IO_DIR, 1u << pin)
                  : m5stamplc_i2c_bit_off(s_dev, REG_IO_DIR, 1u << pin);
}

static inline esp_err_t set_pull_mode(uint8_t pin, bool pull_up)
{
    return pull_up ? m5stamplc_i2c_bit_on(s_dev, REG_PULL_SEL, 1u << pin)
                   : m5stamplc_i2c_bit_off(s_dev, REG_PULL_SEL, 1u << pin);
}

static inline esp_err_t set_high_z(uint8_t pin, bool hi_z)
{
    return hi_z ? m5stamplc_i2c_bit_on(s_dev, REG_HIGH_Z, 1u << pin)
                : m5stamplc_i2c_bit_off(s_dev, REG_HIGH_Z, 1u << pin);
}

static inline esp_err_t write_pin(uint8_t pin, bool level)
{
    return level ? m5stamplc_i2c_bit_on(s_dev, REG_OUT_STATE, 1u << pin)
                 : m5stamplc_i2c_bit_off(s_dev, REG_OUT_STATE, 1u << pin);
}

esp_err_t m5stamplc_ioe_a_init(void)
{
    esp_err_t err = m5stamplc_i2c_add_device(PI4IOE_ADDR, 400000, &s_dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "add_device failed: %s", esp_err_to_name(err));
        return err;
    }

    uint8_t id = 0;
    if (m5stamplc_i2c_read_reg8(s_dev, REG_DEVICE_ID, &id) != ESP_OK || id == 0) {
        ESP_LOGE(TAG, "PI4IOE5V6408 not responding (id=0x%02X)", id);
        return ESP_ERR_NOT_FOUND;
    }

    /* Buttons: input, pull-up, output driver disabled */
    set_direction(PIN_BTN_A, false);
    set_pull_mode(PIN_BTN_A, true);
    set_high_z(PIN_BTN_A, false);

    set_direction(PIN_BTN_B, false);
    set_pull_mode(PIN_BTN_B, true);
    set_high_z(PIN_BTN_B, false);

    set_direction(PIN_BTN_C, false);
    set_pull_mode(PIN_BTN_C, true);
    set_high_z(PIN_BTN_C, false);

    /* Backlight: output, initially Hi-Z/off */
    set_direction(PIN_BACKLIGHT, true);
    set_pull_mode(PIN_BACKLIGHT, false);
    set_high_z(PIN_BACKLIGHT, false);
    write_pin(PIN_BACKLIGHT, true); /* active-low -> true(1)=off */

    /* Status light R/G/B: output, initially Hi-Z (off) */
    for (uint8_t pin = PIN_LIGHT_B; pin <= PIN_LIGHT_R; pin++) {
        set_direction(pin, true);
        set_pull_mode(pin, false);
        set_high_z(pin, true);
    }

    /* Clear & disable interrupts (unused by this component) */
    uint8_t dummy;
    m5stamplc_i2c_read_reg8(s_dev, REG_INT_STAT, &dummy);
    m5stamplc_i2c_write_reg8(s_dev, REG_INT_MASK, 0xFF);

    return ESP_OK;
}

void m5stamplc_ioe_a_set_status_light(uint8_t r, uint8_t g, uint8_t b)
{
    if (s_dev == NULL) {
        return;
    }

    /* 各チャンネルは負論理駆動: 消灯時は Hi-Z, 点灯時は出力有効+Low出力 */
    if (r == 0) {
        set_high_z(PIN_LIGHT_R, true);
    } else {
        set_high_z(PIN_LIGHT_R, false);
        write_pin(PIN_LIGHT_R, false);
    }

    if (g == 0) {
        set_high_z(PIN_LIGHT_G, true);
    } else {
        set_high_z(PIN_LIGHT_G, false);
        write_pin(PIN_LIGHT_G, false);
    }

    if (b == 0) {
        set_high_z(PIN_LIGHT_B, true);
    } else {
        set_high_z(PIN_LIGHT_B, false);
        write_pin(PIN_LIGHT_B, false);
    }
}

void m5stamplc_ioe_a_set_backlight(bool on)
{
    if (s_dev == NULL) {
        return;
    }
    set_high_z(PIN_BACKLIGHT, !on);
    write_pin(PIN_BACKLIGHT, !on); /* active-low */
}

uint8_t m5stamplc_ioe_a_read_buttons_raw(void)
{
    if (s_dev == NULL) {
        return 0;
    }
    uint8_t value = 0xFF;
    if (m5stamplc_i2c_read_reg8(s_dev, REG_IN_STATE, &value) != ESP_OK) {
        return 0;
    }
    uint8_t pressed = 0;
    if (!(value & (1u << PIN_BTN_A))) pressed |= (1u << 0);
    if (!(value & (1u << PIN_BTN_B))) pressed |= (1u << 1);
    if (!(value & (1u << PIN_BTN_C))) pressed |= (1u << 2);
    return pressed;
}
