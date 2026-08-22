/*
 * m5stamplc_button.h (private)
 *
 * 前面ボタン A/B/C のチャタリング除去 + isPressed/wasPressed/wasReleased 相当。
 * IO Expander A から生の押下状態を取得し update() 毎に評価する。
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include "m5stamplc.h"

#ifdef __cplusplus
extern "C" {
#endif

void m5stamplc_button_init(void);
void m5stamplc_button_update(void);

bool m5stamplc_button_is_pressed(m5stamplc_btn_t btn);
bool m5stamplc_button_was_pressed(m5stamplc_btn_t btn);
bool m5stamplc_button_was_released(m5stamplc_btn_t btn);

#ifdef __cplusplus
}
#endif
