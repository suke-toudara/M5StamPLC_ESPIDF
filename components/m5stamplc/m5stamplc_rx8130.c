#include "m5stamplc_rx8130.h"
#include "m5stamplc_i2c.h"
#include "esp_log.h"

static const char *TAG = "m5stamplc_rx8130";

#define RX8130_ADDR 0x32

#define REG_SEC   0x10
#define REG_MIN   0x11
#define REG_HOUR  0x12
#define REG_WDAY  0x13
#define REG_MDAY  0x14
#define REG_MONTH 0x15
#define REG_YEAR  0x16
#define REG_FLAG  0x1D
#define REG_CTRL0 0x1E
#define REG_CTRL1 0x1F

#define BIT_CTRL_STOP 0x40

static i2c_master_dev_handle_t s_dev = NULL;

static uint8_t bcd2dec(uint8_t val)
{
    return (val >> 4) * 10 + (val & 0x0F);
}

static uint8_t dec2bcd(uint8_t val)
{
    return (uint8_t)(((val / 10) << 4) + (val % 10));
}

static bool is_leap_year(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

/* month: 1-12 */
static int days_in_month(int month, int year)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && is_leap_year(year)) {
        return 29;
    }
    if (month < 1 || month > 12) {
        return 31;
    }
    return days[month - 1];
}

esp_err_t m5stamplc_rx8130_init(void)
{
    esp_err_t err = m5stamplc_i2c_add_device(RX8130_ADDR, 400000, &s_dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "add_device failed: %s", esp_err_to_name(err));
        return err;
    }

    /* Enable backup battery charging */
    uint8_t ctrl1 = 0;
    if (m5stamplc_i2c_read_reg8(s_dev, REG_CTRL1, &ctrl1) != ESP_OK) {
        ESP_LOGE(TAG, "RX8130 not responding");
        return ESP_ERR_NOT_FOUND;
    }
    ctrl1 |= 0x30;
    m5stamplc_i2c_write_reg8(s_dev, REG_CTRL1, ctrl1);

    /* Disable IRQ and clear flags */
    m5stamplc_i2c_write_reg8(s_dev, REG_CTRL0, 0x00);
    m5stamplc_i2c_write_reg8(s_dev, REG_FLAG, 0x00);

    return ESP_OK;
}

void m5stamplc_rx8130_set_time(const struct tm *time)
{
    if (s_dev == NULL || time == NULL) {
        return;
    }

    uint8_t rbuf = 0;
    m5stamplc_i2c_read_reg8(s_dev, REG_CTRL0, &rbuf);
    m5stamplc_i2c_write_reg8(s_dev, REG_CTRL0, rbuf | BIT_CTRL_STOP);

    uint8_t date[7] = {
        dec2bcd((uint8_t)time->tm_sec),
        dec2bcd((uint8_t)time->tm_min),
        dec2bcd((uint8_t)time->tm_hour),
        dec2bcd((uint8_t)time->tm_wday),
        dec2bcd((uint8_t)time->tm_mday),
        dec2bcd((uint8_t)(time->tm_mon + 1)),
        dec2bcd((uint8_t)((time->tm_year - 100) % 100)),
    };
    m5stamplc_i2c_write_regs(s_dev, REG_SEC, date, sizeof(date));

    m5stamplc_i2c_read_reg8(s_dev, REG_CTRL0, &rbuf);
    m5stamplc_i2c_write_reg8(s_dev, REG_CTRL0, rbuf & (uint8_t)~BIT_CTRL_STOP);
}

void m5stamplc_rx8130_get_time(struct tm *time)
{
    if (s_dev == NULL || time == NULL) {
        return;
    }

    uint8_t date[7] = {0};
    m5stamplc_i2c_read_regs(s_dev, REG_SEC, date, sizeof(date));

    time->tm_sec  = bcd2dec(date[REG_SEC - 0x10] & 0x7F);
    time->tm_min  = bcd2dec(date[REG_MIN - 0x10] & 0x7F);
    time->tm_hour = bcd2dec(date[REG_HOUR - 0x10] & 0x3F); /* 24h only */
    time->tm_mday = bcd2dec(date[REG_MDAY - 0x10] & 0x3F);
    time->tm_wday = bcd2dec(date[REG_WDAY - 0x10] & 0x7F);

    int rtc_month = bcd2dec(date[REG_MONTH - 0x10] & 0x1F); /* 1-12 */
    int rtc_year  = bcd2dec(date[REG_YEAR - 0x10]) + 100;   /* tm_year base (1900) */

    time->tm_mon  = rtc_month - 1;
    time->tm_year = rtc_year;

    /* RX8130 does not auto-roll invalid day/month combinations; correct and
     * write the fix back so it does not repeat on the next read. */
    bool changed = false;

    int max_mday = days_in_month(rtc_month, rtc_year + 1900);
    if (time->tm_mday > max_mday) {
        time->tm_mday = 1;
        rtc_month++;
        if (rtc_month > 12) {
            rtc_month = 1;
            rtc_year++;
        }
        time->tm_mon  = rtc_month - 1;
        time->tm_year = rtc_year;
        changed       = true;
    } else if (rtc_month > 12) {
        rtc_month     = 1;
        rtc_year++;
        time->tm_mon  = rtc_month - 1;
        time->tm_year = rtc_year;
        changed       = true;
    } else if (rtc_month < 1) {
        rtc_month     = 12;
        rtc_year--;
        time->tm_mon  = rtc_month - 1;
        time->tm_year = rtc_year;
        changed       = true;
    }

    if (changed) {
        uint8_t rbuf = 0;
        m5stamplc_i2c_read_reg8(s_dev, REG_CTRL0, &rbuf);
        m5stamplc_i2c_write_reg8(s_dev, REG_CTRL0, rbuf | BIT_CTRL_STOP);

        uint8_t date_regs[4] = {
            dec2bcd((uint8_t)time->tm_wday),
            dec2bcd((uint8_t)time->tm_mday),
            dec2bcd((uint8_t)rtc_month),
            dec2bcd((uint8_t)((rtc_year - 100) % 100)),
        };
        m5stamplc_i2c_write_regs(s_dev, REG_WDAY, date_regs, sizeof(date_regs));

        m5stamplc_i2c_read_reg8(s_dev, REG_CTRL0, &rbuf);
        m5stamplc_i2c_write_reg8(s_dev, REG_CTRL0, rbuf & (uint8_t)~BIT_CTRL_STOP);
    }
}
