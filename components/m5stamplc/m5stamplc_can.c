#include "m5stamplc_can.h"
#include "m5stamplc_pins.h"
#include "driver/twai.h"
#include "esp_log.h"

static const char *TAG = "m5stamplc_can";

esp_err_t m5stamplc_can_init(uint32_t baudrate)
{
    twai_timing_config_t t_config;
    switch (baudrate) {
        case 25000: t_config = (twai_timing_config_t)TWAI_TIMING_CONFIG_25KBITS(); break;
        case 50000: t_config = (twai_timing_config_t)TWAI_TIMING_CONFIG_50KBITS(); break;
        case 100000: t_config = (twai_timing_config_t)TWAI_TIMING_CONFIG_100KBITS(); break;
        case 125000: t_config = (twai_timing_config_t)TWAI_TIMING_CONFIG_125KBITS(); break;
        case 250000: t_config = (twai_timing_config_t)TWAI_TIMING_CONFIG_250KBITS(); break;
        case 500000: t_config = (twai_timing_config_t)TWAI_TIMING_CONFIG_500KBITS(); break;
        case 800000: t_config = (twai_timing_config_t)TWAI_TIMING_CONFIG_800KBITS(); break;
        case 1000000:
        default: t_config = (twai_timing_config_t)TWAI_TIMING_CONFIG_1MBITS(); break;
    }

    twai_general_config_t g_config =
        TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)M5STAMPLC_PIN_CAN_TX, (gpio_num_t)M5STAMPLC_PIN_CAN_RX, TWAI_MODE_NORMAL);
    twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    esp_err_t err = twai_driver_install(&g_config, &t_config, &f_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "twai_driver_install failed: %s", esp_err_to_name(err));
        return err;
    }

    err = twai_start();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "twai_start failed: %s", esp_err_to_name(err));
        return err;
    }

    return ESP_OK;
}
