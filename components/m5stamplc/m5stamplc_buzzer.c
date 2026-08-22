#include "m5stamplc_buzzer.h"
#include "m5stamplc_pins.h"
#include "driver/ledc.h"
#include "esp_timer.h"
#include "esp_log.h"

static const char *TAG = "m5stamplc_buzzer";

#define LEDC_MODE      LEDC_LOW_SPEED_MODE
#define LEDC_TIMER     LEDC_TIMER_0
#define LEDC_CHANNEL   LEDC_CHANNEL_0
#define LEDC_RES_BITS  LEDC_TIMER_10_BIT
#define LEDC_DUTY_50PC (1u << (LEDC_RES_BITS - 1))

static esp_timer_handle_t s_stop_timer = NULL;
static bool s_initialized              = false;

static void stop_timer_cb(void *arg)
{
    (void)arg;
    ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, 0);
    ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);
}

esp_err_t m5stamplc_buzzer_init(void)
{
    ledc_timer_config_t timer_cfg = {
        .speed_mode      = LEDC_MODE,
        .duty_resolution = LEDC_RES_BITS,
        .timer_num       = LEDC_TIMER,
        .freq_hz         = 2000,
        .clk_cfg         = LEDC_AUTO_CLK,
    };
    esp_err_t err = ledc_timer_config(&timer_cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "ledc_timer_config failed: %s", esp_err_to_name(err));
        return err;
    }

    ledc_channel_config_t ch_cfg = {
        .gpio_num   = M5STAMPLC_PIN_BUZZ,
        .speed_mode = LEDC_MODE,
        .channel    = LEDC_CHANNEL,
        .timer_sel  = LEDC_TIMER,
        .duty       = 0,
        .hpoint     = 0,
    };
    err = ledc_channel_config(&ch_cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "ledc_channel_config failed: %s", esp_err_to_name(err));
        return err;
    }

    esp_timer_create_args_t timer_args = {
        .callback = stop_timer_cb,
        .name     = "m5stamplc_buzz",
    };
    err = esp_timer_create(&timer_args, &s_stop_timer);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_timer_create failed: %s", esp_err_to_name(err));
        return err;
    }

    s_initialized = true;
    return ESP_OK;
}

void m5stamplc_buzzer_tone(uint32_t frequency, uint32_t duration_ms)
{
    if (!s_initialized || frequency == 0) {
        return;
    }

    if (esp_timer_is_active(s_stop_timer)) {
        esp_timer_stop(s_stop_timer);
    }

    ledc_set_freq(LEDC_MODE, LEDC_TIMER, frequency);
    ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, LEDC_DUTY_50PC);
    ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);

    if (duration_ms > 0) {
        esp_timer_start_once(s_stop_timer, (uint64_t)duration_ms * 1000ULL);
    }
}

void m5stamplc_buzzer_no_tone(void)
{
    if (!s_initialized) {
        return;
    }
    if (esp_timer_is_active(s_stop_timer)) {
        esp_timer_stop(s_stop_timer);
    }
    ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, 0);
    ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);
}
