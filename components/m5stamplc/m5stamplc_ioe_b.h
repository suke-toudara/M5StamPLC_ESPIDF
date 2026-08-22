/*
 * m5stamplc_ioe_b.h (private)
 *
 * IO Expander B: AW9523 (I2C addr 0x59)
 * 用途: PLC リレー出力 x4 (AW9523 pin0-3), PLC デジタル入力 x8
 *       (AW9523 pin4-7,12-15)
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t m5stamplc_ioe_b_init(void);

bool m5stamplc_ioe_b_read_input(uint8_t channel);
bool m5stamplc_ioe_b_read_relay(uint8_t channel);
void m5stamplc_ioe_b_write_relay(uint8_t channel, bool state);
void m5stamplc_ioe_b_write_all_relay(uint8_t relay_state);

#ifdef __cplusplus
}
#endif
