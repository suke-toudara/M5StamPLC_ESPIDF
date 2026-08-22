/*
 * m5stamplc_rx8130.h (private)
 *
 * RX8130CE RTC (I2C addr 0x32)
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <time.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t m5stamplc_rx8130_init(void);
void m5stamplc_rx8130_get_time(struct tm *time);
void m5stamplc_rx8130_set_time(const struct tm *time);

#ifdef __cplusplus
}
#endif
