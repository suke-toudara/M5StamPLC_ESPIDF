/*
 * m5stamplc_ioe_a.h (private)
 *
 * IO Expander A: PI4IOE5V6408 (I2C addr 0x43)
 * 用途: ステータスライト RGB (pin4=B, pin5=G, pin6=R), LCD バックライト
 *       (pin7, 負論理), 前面ボタン A/B/C (pin2/1/0, 負論理・プルアップ入力)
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

esp_err_t m5stamplc_ioe_a_init(void);

void m5stamplc_ioe_a_set_status_light(uint8_t r, uint8_t g, uint8_t b);
void m5stamplc_ioe_a_set_backlight(bool on);

/** 3ボタン (A=bit0, B=bit1, C=bit2) の生の押下状態を一括取得する (押下=1) */
uint8_t m5stamplc_ioe_a_read_buttons_raw(void);

#ifdef __cplusplus
}
#endif
