/*
 * m5stamplc_pins.h
 *
 * M5StamPLC (SKU:K141) の GPIO 割り当て定義。
 *
 * 参照元:
 *  - https://docs.m5stack.com/ja/core/StamPLC
 *  - https://github.com/m5stack/M5StamPLC (Arduino 版, src/pin_config.h)
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------------------ */
/* LCD (ST7789, 1.14inch)                                                    */
/* ------------------------------------------------------------------------ */
#define M5STAMPLC_PIN_LCD_MOSI 8
#define M5STAMPLC_PIN_LCD_MISO 9
#define M5STAMPLC_PIN_LCD_SCLK 7
#define M5STAMPLC_PIN_LCD_DC   6
#define M5STAMPLC_PIN_LCD_CS   12
#define M5STAMPLC_PIN_LCD_RST  3
#define M5STAMPLC_PIN_LCD_BUSY (-1)
#define M5STAMPLC_PIN_LCD_BL   (-1) /* バックライトは IO Expander A 経由 (本コンポーネント側で制御) */

/* ------------------------------------------------------------------------ */
/* micro SD カードスロット (LCD と SPI バスを共有)                          */
/* ------------------------------------------------------------------------ */
#define M5STAMPLC_PIN_SD_CS   10
#define M5STAMPLC_PIN_SD_MOSI 8
#define M5STAMPLC_PIN_SD_MISO 9
#define M5STAMPLC_PIN_SD_SCK  7

/* ------------------------------------------------------------------------ */
/* 内部 I2C バス (RTC / 温度 / 電流電圧 / IO Expander A・B)                 */
/* ------------------------------------------------------------------------ */
#define M5STAMPLC_PIN_I2C_SDA 13
#define M5STAMPLC_PIN_I2C_SCL 15
#define M5STAMPLC_PIN_I2C_IRQ 14 /* IO Expander 割り込み (本コンポーネントでは未使用) */

/* ------------------------------------------------------------------------ */
/* Grove ポート (RED / BLUE, 外部 I2C として利用可能。本体機能とは独立)      */
/* ------------------------------------------------------------------------ */
#define M5STAMPLC_PIN_GROVE_RED_SDA  2
#define M5STAMPLC_PIN_GROVE_RED_SCL  1
#define M5STAMPLC_PIN_GROVE_BLUE_SDA 5
#define M5STAMPLC_PIN_GROVE_BLUE_SCL 4

/* ------------------------------------------------------------------------ */
/* ブザー                                                                    */
/* ------------------------------------------------------------------------ */
#define M5STAMPLC_PIN_BUZZ 44

/* ------------------------------------------------------------------------ */
/* RS485 (Modbus 用, UART1 半二重)                                          */
/* ------------------------------------------------------------------------ */
#define M5STAMPLC_PIN_485_TX  0
#define M5STAMPLC_PIN_485_RX  39
#define M5STAMPLC_PIN_485_DIR 46

/* ------------------------------------------------------------------------ */
/* CAN (TWAI)                                                                */
/* ------------------------------------------------------------------------ */
#define M5STAMPLC_PIN_CAN_TX 42
#define M5STAMPLC_PIN_CAN_RX 43

/* ------------------------------------------------------------------------ */
/* アラート LED (単色, GPIO 直結)                                            */
/* ------------------------------------------------------------------------ */
#define M5STAMPLC_PIN_ALERT_LED 21

#ifdef __cplusplus
}
#endif
