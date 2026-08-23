/*
 * m5stamplc.h
 *
 * M5StamPLC (SKU:K141) 用 ESP-IDF ネイティブコンポーネント。
 *
 * Arduino 版ライブラリ (https://github.com/m5stack/M5StamPLC) の
 * `M5StamPLC.xxx()` 関数群と対応する ESP-IDF (C言語) API を提供する。
 *
 *   Arduino版                                  ESP-IDF版 (本コンポーネント)
 *   ------------------------------------------ ----------------------------------------
 *   M5StamPLC.begin()                          m5stamplc_begin()
 *   M5StamPLC.update()                         m5stamplc_update()
 *   M5StamPLC.setStatusLight(r,g,b)            m5stamplc_set_status_light(r,g,b)
 *   M5StamPLC.setBacklight(on)                 m5stamplc_set_backlight(on)
 *   M5StamPLC.readPlcInput(ch)                 m5stamplc_read_plc_input(ch)
 *   M5StamPLC.readPlcRelay(ch)                 m5stamplc_read_plc_relay(ch)
 *   M5StamPLC.writePlcRelay(ch,state)          m5stamplc_write_plc_relay(ch,state)
 *   M5StamPLC.writePlcAllRelay(state)          m5stamplc_write_plc_all_relay(state)
 *   M5StamPLC.getRtcTime(&tm)                  m5stamplc_get_rtc_time(&tm)
 *   M5StamPLC.setRtcTime(&tm)                  m5stamplc_set_rtc_time(&tm)
 *   M5StamPLC.getTemp()                        m5stamplc_get_temp()
 *   M5StamPLC.getPowerVoltage()                m5stamplc_get_power_voltage()
 *   M5StamPLC.getIoSocketOutputCurrent()       m5stamplc_get_io_socket_output_current()
 *   M5StamPLC.tone(freq,duration)              m5stamplc_tone(freq,duration_ms)
 *   M5StamPLC.noTone()                         m5stamplc_no_tone()
 *   M5StamPLC.BtnA().isPressed()               m5stamplc_btn_is_pressed(M5STAMPLC_BTN_A)
 *   M5StamPLC.BtnA().wasPressed()              m5stamplc_btn_was_pressed(M5STAMPLC_BTN_A)
 *   M5StamPLC.BtnA().wasReleased()             m5stamplc_btn_was_released(M5STAMPLC_BTN_A)
 *
 * 対応範囲や制限事項の詳細は README.md を参照。
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include "esp_err.h"
#include "m5stamplc_pins.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief M5StamPLC 初期化コンフィグ
 *
 * Arduino 版の `M5_STAMPLC::Config_t` に対応する。
 * M5STAMPLC_CONFIG_DEFAULT() マクロで既定値を得られる。
 */
typedef struct {
    bool enable_can;      /*!< true で CAN (TWAI) を初期化する */
    uint32_t can_baudrate; /*!< CAN ボーレート [bps]。
                                 25000/50000/100000/125000/250000/500000/800000/1000000 のいずれか */

    bool enable_modbus_slave;    /*!< true で Modbus RTU スレーブ (RS485) を初期化する */
    uint8_t modbus_slave_id;     /*!< Modbus スレーブアドレス (1-247), 既定 1 */
    uint32_t modbus_baudrate;    /*!< Modbus (RS485) ボーレート [bps], 既定 115200 */
} m5stamplc_config_t;

/** m5stamplc_config_t の既定値 (CAN 無効, Modbus 無効, 1Mbps/115200bps) */
#define M5STAMPLC_CONFIG_DEFAULT()      \
    (m5stamplc_config_t)                \
    {                                   \
        .enable_can          = false,   \
        .can_baudrate        = 1000000, \
        .enable_modbus_slave = false,   \
        .modbus_slave_id     = 1,       \
        .modbus_baudrate     = 115200,  \
    }

/** ボタン識別子 (筐体正面の A/B/C ボタン) */
typedef enum {
    M5STAMPLC_BTN_A = 0,
    M5STAMPLC_BTN_B = 1,
    M5STAMPLC_BTN_C = 2,
} m5stamplc_btn_t;

/**
 * @brief M5StamPLC を初期化する
 *
 * 内部 I2C バス、IO Expander A/B、LM75B (温度)、INA226 (電源電流電圧)、
 * RX8130 (RTC)、ブザー用 LEDC を初期化する。config->enable_can が true の
 * 場合は TWAI (CAN) ドライバも初期化して開始する。
 *
 * 一度だけ呼び出すこと (Arduino 版の `M5StamPLC.begin()` に相当)。
 *
 * @param config 初期化設定。NULL を渡すと M5STAMPLC_CONFIG_DEFAULT() が使われる
 * @return ESP_OK 成功
 *         ESP_ERR_INVALID_STATE 二重初期化
 *         その他 I2C/CAN 初期化に失敗した場合の esp_err_t
 */
esp_err_t m5stamplc_begin(const m5stamplc_config_t *config);

/**
 * @brief 周期的に呼び出す更新処理
 *
 * ボタン A/B/C のチャタリング除去と状態遷移 (押下/離した瞬間) を更新する。
 * Arduino 版の `M5StamPLC.update()` (内部で M5.update() を呼びボタン状態を
 * 更新している) に相当。ボタンの isPressed/wasPressed/wasReleased を使う
 * 場合はループ内で定期的に呼び出すこと。
 */
void m5stamplc_update(void);

/* -------------------------------------------------------------------------- */
/*                              ステータスライト / LCD                        */
/* -------------------------------------------------------------------------- */

/**
 * @brief 本体前面のステータス LED (RGB) を設定する
 *
 * 各色は 0 で消灯、0 以外で点灯の 2値制御 (PWM 調光は非対応。ハードウェア上
 * IO Expander の GPIO で直接駆動しているため)。
 *
 * @param r 0=赤消灯, 非0=赤点灯
 * @param g 0=緑消灯, 非0=緑点灯
 * @param b 0=青消灯, 非0=青点灯
 */
void m5stamplc_set_status_light(uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief LCD バックライトの ON/OFF を切り替える
 *
 * @param on true で点灯, false で消灯
 */
void m5stamplc_set_backlight(bool on);

/* -------------------------------------------------------------------------- */
/*                                  PLC I/O                                   */
/* -------------------------------------------------------------------------- */

/**
 * @brief PLC デジタル入力を読み取る
 *
 * @param channel 入力チャンネル 0-7
 * @return true=Hi, false=Lo (channel が範囲外の場合も false)
 */
bool m5stamplc_read_plc_input(uint8_t channel);

/**
 * @brief PLC リレーの現在の出力状態を読み戻す
 *
 * @param channel リレーチャンネル 0-3
 * @return true=ON, false=OFF (channel が範囲外の場合も false)
 */
bool m5stamplc_read_plc_relay(uint8_t channel);

/**
 * @brief PLC リレーを1chずつ設定する
 *
 * @param channel リレーチャンネル 0-3
 * @param state true=ON, false=OFF
 */
void m5stamplc_write_plc_relay(uint8_t channel, bool state);

/**
 * @brief PLC リレー4ch分を一括設定する
 *
 * @param relay_state bit0=ch0 ... bit3=ch3 (1=ON, 0=OFF)
 */
void m5stamplc_write_plc_all_relay(uint8_t relay_state);

/* -------------------------------------------------------------------------- */
/*                                    RTC                                    */
/* -------------------------------------------------------------------------- */

/**
 * @brief RTC (RX8130) から現在時刻を取得する
 *
 * @param[out] time 取得結果を書き込む struct tm へのポインタ (NULL 不可)
 */
void m5stamplc_get_rtc_time(struct tm *time);

/**
 * @brief RTC (RX8130) に時刻を設定する
 *
 * @param time 設定する時刻 (tm_year は 1900年基準、tm_mon は 0-11) (NULL 不可)
 */
void m5stamplc_set_rtc_time(const struct tm *time);

/* -------------------------------------------------------------------------- */
/*                             センサー (温度/電源)                           */
/* -------------------------------------------------------------------------- */

/**
 * @brief LM75B の測定温度を取得する
 * @return 温度 [°C]
 */
float m5stamplc_get_temp(void);

/**
 * @brief INA226 で測定した電源バス電圧を取得する
 * @return 電圧 [V]
 */
float m5stamplc_get_power_voltage(void);

/**
 * @brief INA226 で測定した右側 IO ソケット出力電流を取得する
 * @return 電流 [A]
 */
float m5stamplc_get_io_socket_output_current(void);

/* -------------------------------------------------------------------------- */
/*                                   ブザー                                   */
/* -------------------------------------------------------------------------- */

/**
 * @brief ブザーを鳴らす (LEDC PWM, 非ブロッキング)
 *
 * @param frequency 周波数 [Hz]
 * @param duration_ms 鳴動時間 [ms]。0 を指定すると m5stamplc_no_tone() を
 *                     呼ぶまで鳴り続ける
 */
void m5stamplc_tone(uint32_t frequency, uint32_t duration_ms);

/**
 * @brief ブザーの鳴動を停止する
 */
void m5stamplc_no_tone(void);

/* -------------------------------------------------------------------------- */
/*                                   ボタン                                   */
/* -------------------------------------------------------------------------- */

/**
 * @brief ボタンが現在押されているか
 * @param btn 対象ボタン
 * @return true=押されている
 */
bool m5stamplc_btn_is_pressed(m5stamplc_btn_t btn);

/**
 * @brief 直前の m5stamplc_update() 呼び出しでボタンが押された瞬間だったか
 * @param btn 対象ボタン
 * @return true=押された瞬間
 */
bool m5stamplc_btn_was_pressed(m5stamplc_btn_t btn);

/**
 * @brief 直前の m5stamplc_update() 呼び出しでボタンが離された瞬間だったか
 * @param btn 対象ボタン
 * @return true=離された瞬間
 */
bool m5stamplc_btn_was_released(m5stamplc_btn_t btn);

/* -------------------------------------------------------------------------- */
/*                          Modbus RTU スレーブ (RS485)                       */
/* -------------------------------------------------------------------------- */

/**
 * @brief Modbus RTU スレーブ (RS485, UART1半二重) レジスタマップ
 *
 * `m5stamplc_begin()` の `config.enable_modbus_slave = true` で有効化する。
 * 有効化すると内部でバックグラウンドタスクが動き、以下のレジスタを
 * 自動更新/反映する。アプリケーション側からの追加操作は不要。
 *
 * Coils (Read/Write):
 *   - Address 0: PLC リレー ch0 (true/false)
 *   - Address 1: PLC リレー ch1 (true/false)
 *   - Address 2: PLC リレー ch2 (true/false)
 *   - Address 3: PLC リレー ch3 (true/false)
 *
 * Input Registers (Read-only):
 *   - Address 0-7:   PLC 入力 ch0-7 (true/false) - 8 registers
 *   - Address 8-9:   温度 (FLOAT32, big-endian word order) - 2 registers
 *   - Address 10-11: 電源バス電圧 (FLOAT32) - 2 registers
 *   - Address 12-13: IO ソケット出力電流 (FLOAT32) - 2 registers
 *
 * FLOAT32 は 2 レジスタ (上位16bit, 下位16bit の順) で表現される。
 */

#ifdef __cplusplus
}
#endif
