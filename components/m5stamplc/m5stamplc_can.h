/*
 * m5stamplc_can.h (private)
 *
 * CAN (TWAI) 初期化。初期化後は ESP-IDF 標準の twai_transmit()/twai_receive()
 * をそのまま利用できる (driver/twai.h)。
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t m5stamplc_can_init(uint32_t baudrate);

#ifdef __cplusplus
}
#endif
