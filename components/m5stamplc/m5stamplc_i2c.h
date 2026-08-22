/*
 * m5stamplc_i2c.h (private)
 *
 * 内部 I2C バス (SDA=13, SCL=15) の初期化と、8bit レジスタ read/write の
 * 共通ヘルパー。各周辺デバイスドライバ (ioe_a/ioe_b/lm75b/ina226/rx8130) から
 * 利用する。
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 内部 I2C バスを初期化する (1度だけ呼ぶ)
 */
esp_err_t m5stamplc_i2c_bus_init(void);

/**
 * @brief 内部 I2C バスに 7bit アドレスのデバイスを追加する
 *
 * @param addr 7bit I2C アドレス
 * @param freq_hz バスクロック [Hz] (通常 400000)
 * @param[out] out_handle 追加されたデバイスハンドル
 */
esp_err_t m5stamplc_i2c_add_device(uint8_t addr, uint32_t freq_hz, i2c_master_dev_handle_t *out_handle);

/** 8bit レジスタ書き込み: [reg][val] */
esp_err_t m5stamplc_i2c_write_reg8(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t val);

/** 8bit レジスタ読み出し */
esp_err_t m5stamplc_i2c_read_reg8(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t *val);

/** 連続 read: reg から len バイト */
esp_err_t m5stamplc_i2c_read_regs(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t *buf, size_t len);

/** 連続 write: reg から len バイト */
esp_err_t m5stamplc_i2c_write_regs(i2c_master_dev_handle_t dev, uint8_t reg, const uint8_t *buf, size_t len);

/** reg の mask ビットを 1 にする (read-modify-write) */
esp_err_t m5stamplc_i2c_bit_on(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t mask);

/** reg の mask ビットを 0 にする (read-modify-write) */
esp_err_t m5stamplc_i2c_bit_off(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t mask);

#ifdef __cplusplus
}
#endif
