/*
 * m5stamplc_modbus.h (private)
 *
 * Modbus RTU スレーブ (RS485, UART1半二重)。espressif/esp-modbus
 * (mbcontroller) をそのまま利用する。レジスタマップは README.md /
 * m5stamplc.h の「Modbus RTU スレーブ」セクションを参照。
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Modbus RTU スレーブを初期化して開始する
 *
 * @param slave_id Modbus スレーブアドレス (1-247)
 * @param baudrate UART ボーレート (例: 115200)
 */
esp_err_t m5stamplc_modbus_init(uint8_t slave_id, uint32_t baudrate);

#ifdef __cplusplus
}
#endif
