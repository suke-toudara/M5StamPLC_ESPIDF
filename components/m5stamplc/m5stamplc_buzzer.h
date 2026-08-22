/*
 * m5stamplc_buzzer.h (private)
 *
 * ブザー (GPIO44) を LEDC PWM で駆動する。
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t m5stamplc_buzzer_init(void);
void m5stamplc_buzzer_tone(uint32_t frequency, uint32_t duration_ms);
void m5stamplc_buzzer_no_tone(void);

#ifdef __cplusplus
}
#endif
