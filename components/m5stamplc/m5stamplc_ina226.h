/*
 * m5stamplc_ina226.h (private)
 *
 * INA226 電源電圧/シャント電流センサー (I2C addr 0x40)
 * シャント抵抗 0.01Ω, 想定最大電流 2.0A で校正する。
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t m5stamplc_ina226_init(void);
float m5stamplc_ina226_get_bus_voltage(void);
float m5stamplc_ina226_get_shunt_current(void);

#ifdef __cplusplus
}
#endif
