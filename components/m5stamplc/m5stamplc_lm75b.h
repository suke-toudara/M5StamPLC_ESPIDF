/*
 * m5stamplc_lm75b.h (private)
 *
 * LM75B 温度センサー (I2C addr 0x48)
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t m5stamplc_lm75b_init(void);
float m5stamplc_lm75b_get_temp(void);

#ifdef __cplusplus
}
#endif
