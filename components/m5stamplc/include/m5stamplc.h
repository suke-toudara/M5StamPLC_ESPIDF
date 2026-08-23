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
 * 呼び出し規約について:
 *  - m5stamplc_begin() は起動シーケンス中に1回だけ、単一タスク (通常は
 *    app_main) から呼び出すこと。他の m5stamplc_xxx() 関数は begin() が
 *    完了した後に呼び出すこと (詳細は各関数の @note を参照)。
 *  - 本ヘッダの関数はいずれも内部で ESP-IDF の I2C マスタードライバ等を
 *    ブロッキング呼び出しするため、割り込みハンドラ (ISR) からは呼び出せない。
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
 * M5STAMPLC_CONFIG_DEFAULT() マクロで既定値 (CAN/Modbus 無効) を得られる。
 *
 * @code
 * m5stamplc_config_t config = M5STAMPLC_CONFIG_DEFAULT();
 * config.enable_can   = true;
 * config.can_baudrate = 500000;
 * m5stamplc_begin(&config);
 * @endcode
 */
typedef struct {
    bool enable_can; /*!< true で CAN (TWAI) を初期化して開始する。
                           false の場合 can_baudrate は無視される。 */

    uint32_t can_baudrate; /*!< CAN ボーレート [bps]。
                                 25000/50000/100000/125000/250000/500000/800000/1000000 の
                                 いずれかを指定すること。それ以外の値を指定した場合は
                                 内部で 1000000 (1Mbps) にフォールバックする。 */

    bool enable_modbus_slave; /*!< true で Modbus RTU スレーブ (RS485, UART1半二重) を
                                    初期化して開始する。false の場合
                                    modbus_slave_id/modbus_baudrate は無視される。 */

    uint8_t modbus_slave_id; /*!< Modbus スレーブアドレス。有効範囲は 1-247
                                   (Modbus 仕様上 0 はブロードキャスト用のため
                                   スレーブアドレスとしては指定しないこと)。既定 1。 */

    uint32_t modbus_baudrate; /*!< Modbus (RS485) の UART ボーレート [bps]。
                                    Modbus マスター側と一致させること。既定 115200。 */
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
    M5STAMPLC_BTN_A = 0, /*!< 左端のボタン (IO Expander A pin2) */
    M5STAMPLC_BTN_B = 1, /*!< 中央のボタン (IO Expander A pin1) */
    M5STAMPLC_BTN_C = 2, /*!< 右端のボタン (IO Expander A pin0) */
} m5stamplc_btn_t;

/**
 * @brief M5StamPLC を初期化する
 *
 * 以下の順で各周辺デバイスを初期化する:
 *  -# 内部 I2C バス (SDA=13, SCL=15, 400kHz)
 *  -# IO Expander A (PI4IOE5V6408): ステータス LED, LCD バックライト, ボタン A/B/C
 *  -# IO Expander B (AW9523): PLC リレー出力 x4, PLC デジタル入力 x8
 *  -# LM75B (温度センサー)
 *  -# INA226 (電源バス電圧・IO ソケット電流センサー)
 *  -# RX8130 (RTC)
 *  -# ブザー用 LEDC (LEDC_TIMER_0 / LEDC_CHANNEL_0 を占有する。アプリケーション側で
 *     同じタイマー/チャンネルを他用途に使うと競合するため避けること)
 *  -# `config->enable_can` が true の場合のみ: TWAI (CAN) ドライバ
 *  -# `config->enable_modbus_slave` が true の場合のみ: Modbus RTU スレーブ
 *     (UART_NUM_1 を占有する。アプリケーション側で UART1 を他用途に使うと
 *     競合するため避けること)
 *
 * @note 個々の周辺デバイスの初期化に失敗しても (例: 未搭載/故障による I2C
 *       応答なし) 処理は中断せず次のデバイスへ進む。失敗したデバイスに対応する
 *       API は以後、安全なデフォルト値 (false/0.0f など) を返すだけになる
 *       (詳細は各関数の @note を参照)。個別の失敗有無は ESP_LOGE ("m5stamplc"
 *       および各周辺のタグ) のログで確認できる。つまり戻り値が ESP_OK でも
 *       すべてのデバイスが正常初期化されたとは限らない。
 * @note スレッドセーフではない。起動シーケンス中に1回だけ、単一タスクから
 *       呼び出すこと。2回目以降の呼び出しは何も初期化せず
 *       ESP_ERR_INVALID_STATE を返す。
 *
 * @param config 初期化設定へのポインタ。NULL を渡すと
 *               M5STAMPLC_CONFIG_DEFAULT() (CAN/Modbus 無効) が使われる。
 *               呼び出し中のみ参照され、関数内でコピーされるので
 *               呼び出し後に破棄してよい。
 * @return
 *   - ESP_OK: 初期化シーケンスを完了した (前述の通り、個別デバイスの失敗は
 *     含まれない場合がある)
 *   - ESP_ERR_INVALID_STATE: すでに m5stamplc_begin() が呼び出し済み
 *   - その他: 内部 I2C バスの初期化自体に失敗した場合の esp_err_t
 */
esp_err_t m5stamplc_begin(const m5stamplc_config_t *config);

/**
 * @brief 周期的に呼び出す更新処理
 *
 * ボタン A/B/C の生の入力を約20msのチャタリング除去にかけ、状態遷移
 * (押下/離した瞬間) を更新する。m5stamplc_btn_was_pressed() /
 * m5stamplc_btn_was_released() が返すエッジフラグは、直前にこの関数を
 * 呼び出した時点から次に呼び出すまでの間だけ true になる (Arduino 版の
 * `M5StamPLC.update()`、内部的には M5Unified の Button_Class の
 * wasPressed/wasReleased と同じ「1フレーム分だけ有効」というセマンティクス)。
 *
 * @note ボタンの edge 検出関数 (wasPressed/wasReleased) を使う場合は、
 *       メインループ内で定期的に (目安 10〜50ms間隔。デバウンス時間20msより
 *       短い間隔で呼んでも問題はないが取りこぼしは防げない) 呼び出すこと。
 *       呼び出さない/呼び出し間隔が長すぎると isPressed は更新されず、
 *       wasPressed/wasReleased の瞬間を取りこぼす。
 * @note 単一タスクから呼び出す前提の設計 (内部状態はグローバルで排他制御は
 *       していない)。複数タスクから同時に呼び出すことは想定していない。
 */
void m5stamplc_update(void);

/* -------------------------------------------------------------------------- */
/*                              ステータスライト / LCD                        */
/* -------------------------------------------------------------------------- */

/**
 * @brief 本体前面のステータス LED (RGB) を設定する
 *
 * 各色は 0 で消灯、0 以外で点灯の2値制御 (PWM 調光は非対応。ハードウェア上
 * IO Expander (PI4IOE5V6408) の GPIO で直接駆動しているため中間輝度は出せない)。
 *
 * @note m5stamplc_begin() で IO Expander A の初期化に失敗している場合、
 *       この関数は何もしない (エラーは返らず無視される)。
 * @note I2C 通信を伴うブロッキング呼び出し (数百マイクロ秒程度)。ISR からは
 *       呼び出せない。
 *
 * @param r 0=赤消灯, 非0=赤点灯
 * @param g 0=緑消灯, 非0=緑点灯
 * @param b 0=青消灯, 非0=青点灯
 */
void m5stamplc_set_status_light(uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief LCD バックライトの ON/OFF を切り替える
 *
 * IO Expander A の GPIO でバックライト用トランジスタを駆動する信号線を
 * 制御するのみで、LCD への描画機能自体は本コンポーネントには含まれない
 * (README.md の「制限事項・未対応機能」参照)。
 *
 * @note m5stamplc_begin() で IO Expander A の初期化に失敗している場合、
 *       この関数は何もしない。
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
 * @note m5stamplc_begin() で IO Expander B の初期化に失敗している場合、
 *       常に false を返す。
 *
 * @param channel 入力チャンネル。有効範囲は 0-7。
 * @return true=Hi, false=Lo。channel が 8 以上 (範囲外) の場合も false を返す
 *         (エラー通知はしない)。
 */
bool m5stamplc_read_plc_input(uint8_t channel);

/**
 * @brief PLC リレーの現在の出力状態を読み戻す
 *
 * m5stamplc_write_plc_relay() / m5stamplc_write_plc_all_relay() で設定した
 * 出力値を IO Expander から読み戻して確認するための関数 (実際にリレー接点が
 * 追従したかどうかまでは保証しない、あくまで IO Expander の出力レジスタの
 * 状態確認)。
 *
 * @note m5stamplc_begin() で IO Expander B の初期化に失敗している場合、
 *       常に false を返す。
 *
 * @param channel リレーチャンネル。有効範囲は 0-3。
 * @return true=ON, false=OFF。channel が 4 以上 (範囲外) の場合も false を
 *         返す (エラー通知はしない)。
 */
bool m5stamplc_read_plc_relay(uint8_t channel);

/**
 * @brief PLC リレーを1chずつ設定する
 *
 * @note m5stamplc_begin() で IO Expander B の初期化に失敗している場合、
 *       この関数は何もしない。
 * @note channel が範囲外 (4以上) の場合は何もしない (エラーは返らず無視される)。
 *
 * @param channel リレーチャンネル。有効範囲は 0-3。
 * @param state true=ON, false=OFF
 */
void m5stamplc_write_plc_relay(uint8_t channel, bool state);

/**
 * @brief PLC リレー4ch分を一括設定する
 *
 * @note m5stamplc_begin() で IO Expander B の初期化に失敗している場合、
 *       この関数は何もしない。
 * @note bit4-bit7 は無視される (物理リレーは4chしか存在しないため)。
 *
 * @param relay_state bit0=ch0, bit1=ch1, bit2=ch2, bit3=ch3 (1=ON, 0=OFF)。
 */
void m5stamplc_write_plc_all_relay(uint8_t relay_state);

/* -------------------------------------------------------------------------- */
/*                                    RTC                                    */
/* -------------------------------------------------------------------------- */

/**
 * @brief RTC (RX8130) から現在時刻を取得する
 *
 * `time->tm_year` は 1900年基準 (例: 2077年なら 177 が入る)、`tm_mon` は
 * 0-11、`tm_hour` は24時間制で返される。`tm_wday` は RTC 内部レジスタの値を
 * そのまま変換して返す (m5stamplc_set_rtc_time() で設定した値がそのまま
 * 読み出される。C標準ライブラリのように自動計算はされない)。
 *
 * @note RX8130 は月末日を超えた日付や不正な月 (13以上/0以下) を自動で
 *       繰り上げ/繰り下げしない。本関数はそのような不正値を検出した場合に
 *       限り自動補正し (`tm_mday`=1へ、月または年を+1するなど)、補正結果を
 *       RTC 本体にも書き戻す。通常運用でこの補正が働くことはない。
 * @note m5stamplc_begin() で RTC の初期化に失敗している場合、または
 *       `time` が NULL の場合、この関数は何もしない (`*time` は更新されない)。
 *
 * @param[out] time 取得結果を書き込む struct tm へのポインタ (NULL 不可)。
 */
void m5stamplc_get_rtc_time(struct tm *time);

/**
 * @brief RTC (RX8130) に時刻を設定する
 *
 * @note `tm_wday` (曜日, 0=日曜) は自動計算されないため、呼び出し側で
 *       正しい値を設定すること。
 * @note m5stamplc_begin() で RTC の初期化に失敗している場合、または
 *       `time` が NULL の場合、この関数は何もしない。
 *
 * @param time 設定する時刻。`tm_year` は1900年基準、`tm_mon` は0-11、
 *             `tm_hour` は24時間制で指定すること (NULL 不可)。
 */
void m5stamplc_set_rtc_time(const struct tm *time);

/* -------------------------------------------------------------------------- */
/*                             センサー (温度/電源)                           */
/* -------------------------------------------------------------------------- */

/**
 * @brief LM75B の測定温度を取得する
 *
 * @note m5stamplc_begin() で LM75B の初期化に失敗している場合、常に 0.0f
 *       を返す (これは有効な測定値と区別できないため、初期化が成功したかは
 *       m5stamplc_begin() 実行時のログで確認すること)。
 *
 * @return 温度 [°C]。分解能 0.125°C。
 */
float m5stamplc_get_temp(void);

/**
 * @brief INA226 で測定した電源バス電圧を取得する
 *
 * @note m5stamplc_begin() で INA226 の初期化に失敗している場合、常に 0.0f
 *       を返す。
 *
 * @return 電圧 [V]。分解能 1.25mV。
 */
float m5stamplc_get_power_voltage(void);

/**
 * @brief INA226 で測定した右側 IO ソケット出力電流を取得する
 *
 * シャント抵抗 0.01Ω・想定最大電流 2.0A で校正済み (Arduino 版と同じ設定)。
 *
 * @note m5stamplc_begin() で INA226 の初期化に失敗している場合、常に 0.0f
 *       を返す。
 *
 * @return 電流 [A]。
 */
float m5stamplc_get_io_socket_output_current(void);

/* -------------------------------------------------------------------------- */
/*                                   ブザー                                   */
/* -------------------------------------------------------------------------- */

/**
 * @brief ブザーを鳴らす (LEDC PWM 50%デューティ, 非ブロッキング)
 *
 * 呼び出すとすぐに (I2C 通信を伴わないため数マイクロ秒で) 指定周波数の
 * 矩形波の出力を開始し、関数は即座に戻る。`duration_ms` に0以外を指定した
 * 場合、内部で esp_timer のワンショットタイマーを仕掛けて指定時間後に自動的
 * に停止する。
 *
 * @note 再生中に本関数を呼び直すと、前回の自動停止タイマーはキャンセルされ
 *       新しい周波数・鳴動時間で再設定される (周波数のポルタメントのような
 *       滑らかな変化はせず、即座に切り替わる)。
 * @note `frequency` に 0 を指定した場合は何もしない (ブザーは変化しない)。
 * @note m5stamplc_begin() で LEDC の初期化に失敗している場合、この関数は
 *       何もしない。
 *
 * @param frequency 周波数 [Hz]。0 を指定すると無視される。
 * @param duration_ms 鳴動時間 [ms]。0 を指定すると m5stamplc_no_tone() を
 *                     呼ぶまで鳴り続ける。
 */
void m5stamplc_tone(uint32_t frequency, uint32_t duration_ms);

/**
 * @brief ブザーの鳴動を停止する
 *
 * 鳴動していない状態で呼び出しても安全 (何もしない)。
 */
void m5stamplc_no_tone(void);

/* -------------------------------------------------------------------------- */
/*                                   ボタン                                   */
/* -------------------------------------------------------------------------- */

/**
 * @brief ボタンが現在押されているか (デバウンス済み状態) を返す
 *
 * @note m5stamplc_update() を定期的に呼び出していないと状態は更新されない。
 * @note `btn` に m5stamplc_btn_t の範囲外の値を渡した場合は false を返す。
 *
 * @param btn 対象ボタン
 * @return true=押されている, false=押されていない
 */
bool m5stamplc_btn_is_pressed(m5stamplc_btn_t btn);

/**
 * @brief 直前の m5stamplc_update() 呼び出しでボタンが押された瞬間だったか
 *
 * エッジ検出用のフラグで、次に m5stamplc_update() を呼び出すまでの間だけ
 * true を維持する (ポーリングして早い者勝ちで消費するタイプではなく、次回
 * update() までは何度読んでも同じ値が返る)。
 *
 * @note m5stamplc_update() を呼び出していない間は false のまま変化しない。
 * @note `btn` に m5stamplc_btn_t の範囲外の値を渡した場合は false を返す。
 *
 * @param btn 対象ボタン
 * @return true=押された瞬間, false=それ以外
 */
bool m5stamplc_btn_was_pressed(m5stamplc_btn_t btn);

/**
 * @brief 直前の m5stamplc_update() 呼び出しでボタンが離された瞬間だったか
 *
 * m5stamplc_btn_was_pressed() と対称の関係にある離した瞬間版。
 * セマンティクスの詳細は m5stamplc_btn_was_pressed() を参照。
 *
 * @param btn 対象ボタン
 * @return true=離された瞬間, false=それ以外
 */
bool m5stamplc_btn_was_released(m5stamplc_btn_t btn);

/* -------------------------------------------------------------------------- */
/*                                 CAN (TWAI)                                 */
/* -------------------------------------------------------------------------- */

/**
 * @brief CAN (TWAI) の利用方法
 *
 * `m5stamplc_begin()` の `config.enable_can = true` で初期化・開始される
 * (ピン: TX=GPIO42, RX=GPIO43。M5STAMPLC_PIN_CAN_TX/RX 参照)。専用のラッパー
 * 関数は用意しておらず、初期化後は ESP-IDF 標準の `driver/twai.h` の
 * `twai_transmit()` / `twai_receive()` をそのまま使用する
 * (Arduino 版の CAN サンプルと同じ使い方)。
 *
 * @note begin() 実行時に `enable_can = false` だった場合、CAN ドライバは
 *       一切初期化されないため `twai_transmit()`/`twai_receive()` は
 *       `ESP_ERR_INVALID_STATE` 等のエラーを返す。
 * @note CAN 初期化に失敗した場合 (例: 既に別の場所で TWAI ドライバを
 *       インストール済みなど) は ESP_LOGE ("m5stamplc_can") にエラーが
 *       出力される。m5stamplc_begin() 自体の戻り値には反映されない。
 */

/* -------------------------------------------------------------------------- */
/*                          Modbus RTU スレーブ (RS485)                       */
/* -------------------------------------------------------------------------- */

/**
 * @brief Modbus RTU スレーブ (RS485, UART1半二重) レジスタマップ
 *
 * `m5stamplc_begin()` の `config.enable_modbus_slave = true` で有効化する
 * (ピン: TX=GPIO0, RX=GPIO39, DIR=GPIO46。M5STAMPLC_PIN_485_* 参照)。
 * 有効化すると内部でバックグラウンドタスクが起動し、Modbus マスターからの
 * 読み書きイベントを検知するたびに以下のレジスタへ最新値を反映する。
 * アプリケーション側からの追加操作は不要 (自動で動き続ける)。
 *
 * Coils (Read/Write):
 *   - Address 0: PLC リレー ch0 (true/false)
 *   - Address 1: PLC リレー ch1 (true/false)
 *   - Address 2: PLC リレー ch2 (true/false)
 *   - Address 3: PLC リレー ch3 (true/false)
 *
 * マスターがこの Coils 領域を読み書き (Read/Write いずれも) するたびに、
 * その時点の Address 0-3 の値が m5stamplc_write_plc_all_relay() 相当の
 * 処理で物理リレーへ即時反映される。
 *
 * Input Registers (Read-only):
 *   - Address 0-7:   PLC 入力 ch0-7 (true/false) - 8 registers
 *   - Address 8-9:   温度 (FLOAT32, big-endian word order) - 2 registers
 *   - Address 10-11: 電源バス電圧 (FLOAT32) - 2 registers
 *   - Address 12-13: IO ソケット出力電流 (FLOAT32) - 2 registers
 *
 * マスターが Input Registers を読むたびに、読まれた領域に対応するセンサー/
 * 入力値がその場で再取得されてから応答される (裏側で定期ポーリングしている
 * わけではなく、読み取りイベント駆動で更新する)。FLOAT32 は2レジスタ
 * (上位16bit, 下位16bit の順) で表現される。
 *
 * @note UART_NUM_1 を占有するため、アプリケーション側で同じ UART を
 *       他用途に使うことはできない。
 * @note Modbus 初期化に失敗した場合 (例: `espressif/esp-modbus`
 *       コンポーネントの解決に失敗、UART 設定の衝突など) は ESP_LOGE
 *       ("m5stamplc_modbus") にエラーが出力される。m5stamplc_begin() 自体の
 *       戻り値には反映されない。
 */

#ifdef __cplusplus
}
#endif
