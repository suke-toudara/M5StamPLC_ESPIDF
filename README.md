# M5StamPLC ESP-IDF Component

[M5StamPLC](https://docs.m5stack.com/ja/core/StamPLC) (SKU:K141) を **Arduino フレームワークを使わず、素の ESP-IDF** から制御するためのコンポーネントです。

公式 Arduino 版ライブラリ [m5stack/M5StamPLC](https://github.com/m5stack/M5StamPLC) の `M5StamPLC.xxx()` 関数群と、
できるだけ同じ感覚で使える ESP-IDF (C言語) API `m5stamplc_xxx()` を提供します。

📖 **[Doxygen API リファレンス (GitHub Pages)](https://suke-toudara.github.io/M5StamPLC_ESPIDF/)**
(main ブランチ更新時に [GitHub Actions](.github/workflows/docs.yml) が自動生成・公開します。
初回のみリポジトリの Settings > Pages > Source を "GitHub Actions" に設定してください)

## 目次

- [対応範囲](#対応範囲)
- [必要環境](#必要環境)
- [使い方](#使い方)
- [ビルド / 書き込み](#ビルド--書き込み)
- [PlatformIO で使う](#platformio-で使う)
- [ピン配置](#ピン配置)
- [搭載デバイスと I2C アドレス](#搭載デバイスと-i2c-アドレス)
- [API リファレンス](#api-リファレンス)
- [Arduino 版との対応表](#arduino-版との対応表)
- [制限事項・未対応機能](#制限事項未対応機能)
- [ライセンス / 謝辞](#ライセンス--謝辞)

## 対応範囲

| 機能                                    | 対応状況 |
| --------------------------------------- | :------: |
| PLC デジタル入力 x8                     | ✅       |
| PLC リレー出力 x4                       | ✅       |
| ステータス LED (RGB)                    | ✅       |
| LCD バックライト ON/OFF                 | ✅       |
| 前面ボタン A/B/C                        | ✅       |
| ブザー (tone/noTone)                    | ✅       |
| 温度センサー (LM75B)                    | ✅       |
| 電源電圧・IO ソケット電流 (INA226)      | ✅       |
| RTC (RX8130)                            | ✅       |
| CAN (TWAI)                              | ✅       |
| Modbus RTU スレーブ (RS485)             | ✅       |
| LCD 描画 (ST7789, M5GFX 相当)           | ❌ (未対応, [制限事項](#制限事項未対応機能)参照) |
| micro SD カード                         | ❌ (未対応)|
| M5StamPLC-AC / M5StamPLC-IO 拡張モジュール | ❌ (未対応)|

## 必要環境

- ESP-IDF **v5.2 以降** (`driver/i2c_master.h` の新 I2C ドライバを使用しているため)
- ターゲット: `esp32s3`
- Modbus RTU スレーブを使う場合は [ESP Component Registry](https://components.espressif.com/) の
  `espressif/esp-modbus` に初回ビルド時にネットワーク経由でアクセスします
  (`components/m5stamplc/idf_component.yml` で依存宣言済み。`idf.py build` が自動取得)

## 使い方

```c
#include "m5stamplc.h"

void app_main(void)
{
    m5stamplc_config_t config = M5STAMPLC_CONFIG_DEFAULT();
    m5stamplc_begin(&config);

    while (1) {
        m5stamplc_update();

        if (m5stamplc_btn_was_pressed(M5STAMPLC_BTN_A)) {
            m5stamplc_tone(523, 100);
        }

        m5stamplc_write_plc_relay(0, m5stamplc_read_plc_input(0));

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
```

一通りの機能 (リレー/入力/センサー/RTC/ボタン/ブザー/ステータスライト) を動かすデモは
[`main/main.c`](main/main.c) を参照してください。

## ビルド / 書き込み

```bash
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```

`components/m5stamplc` はこのリポジトリの `main` から相対パスで参照される通常の
ESP-IDF コンポーネントです。他のプロジェクトで使う場合は `components/m5stamplc`
ディレクトリを丸ごとコピーするか、`EXTRA_COMPONENT_DIRS` で指定してください。

CAN を使う場合は `m5stamplc_config_t` で有効化します:

```c
m5stamplc_config_t config = M5STAMPLC_CONFIG_DEFAULT();
config.enable_can   = true;
config.can_baudrate = 1000000; /* 25000/50000/100000/125000/250000/500000/800000/1000000 */
m5stamplc_begin(&config);

/* 初期化後は ESP-IDF 標準の twai_transmit()/twai_receive() (driver/twai.h) をそのまま使う */
```

Modbus RTU スレーブ (RS485) を使う場合も同様に有効化します:

```c
m5stamplc_config_t config       = M5STAMPLC_CONFIG_DEFAULT();
config.enable_modbus_slave = true;
config.modbus_slave_id     = 1;
config.modbus_baudrate     = 115200;
m5stamplc_begin(&config);

/* 初期化後は内部タスクが自動でレジスタを更新するので追加操作は不要。
 * レジスタマップは #modbus-rtu-スレーブ-rs485 を参照 */
```

## PlatformIO で使う

本コンポーネントは Arduino ライブラリではなく **素の ESP-IDF コンポーネント**です。
PlatformIO で使う場合は `framework = arduino` の `lib_deps` (Library Dependency
Finder) の対象にはならないので注意してください。`framework = espidf` の
PlatformIO プロジェクトであれば、PlatformIO は内部で通常の `idf.py`/CMake
ビルドをそのまま呼び出しているだけなので、素の ESP-IDF と同じ方法で
コンポーネントを追加できます。

### 方法A: コンポーネントをプロジェクトにコピーする (最も簡単)

PlatformIO の espidf プロジェクトも `platformio.ini` と同じ階層に `components/`
ディレクトリを置けば自動的にコンポーネントとして認識されます
(素の `idf.py` プロジェクトと同じ仕組みで、`EXTRA_COMPONENT_DIRS` の追記は不要)。

```
my-project/
├── platformio.ini
├── src/                    # PlatformIO espidf では main/ の代わりに src/
│   ├── CMakeLists.txt
│   └── main.c
└── components/
    └── m5stamplc/          # このリポジトリの components/m5stamplc をコピー
```

```ini
; platformio.ini
[env:m5stamplc]
platform  = espressif32
board     = esp32-s3-devkitc-1   ; StamPLC は ESP32-S3
framework = espidf
```

```c
// src/main.c
#include "m5stamplc.h"

void app_main(void)
{
    m5stamplc_config_t config = M5STAMPLC_CONFIG_DEFAULT();
    m5stamplc_begin(&config);
    /* ... */
}
```

Modbus RTU スレーブを使う場合は `components/m5stamplc/idf_component.yml` も
一緒にコピーされるので、初回ビルド時に ESP-IDF Component Manager が
`espressif/esp-modbus` を自動取得します (PlatformIO も内部で `idf.py` の
Component Manager をそのまま使うため、追加設定は不要です)。

### 方法B: ESP-IDF Component Manager でこのリポジトリを直接参照する

コンポーネントをコピーせず、常に最新版を取得したい場合は、プロジェクト側の
`src/idf_component.yml` (無ければ新規作成) に git 依存として追加します
(`platformio.ini` 自体には依存を書く専用構文は無く、ESP-IDF 標準の
`idf_component.yml` がそのまま使われる点に注意してください):

```yaml
# src/idf_component.yml
dependencies:
  m5stamplc:
    git: https://github.com/suke-toudara/M5StamPLC_ESPIDF.git
    path: components/m5stamplc
    # version: "main" # 特定のブランチ/タグ/コミットを固定したい場合に指定
```

この状態で `pio run` (内部で `idf.py build`相当) を実行すると、Component
Manager が自動的にリポジトリを取得して `managed_components/` 以下に配置します。

### 補足

- `framework = arduino, espidf` (Arduino as ESP-IDF component) の構成でも、
  ESP-IDF 側のビルド経路は上記と同じなので、方法A/Bどちらも利用できます。
- 本コンポーネント自体は ESP-IDF v5.2 以降が前提のため、PlatformIO の
  `platform = espressif32` のバージョンが古い (bundled ESP-IDF が v5.2 未満) 場合は
  `platform_packages` で新しい `framework-espidf` を指定するか、
  `platform = espressif32@^6` 以降を使用してください。

## ピン配置

出典: [M5StamPLC 公式ドキュメント](https://docs.m5stack.com/ja/core/StamPLC) および
Arduino 版ライブラリ `src/pin_config.h`。`components/m5stamplc/include/m5stamplc_pins.h`
に `M5STAMPLC_PIN_xxx` マクロとして定義しています。

| 用途                    | GPIO                                              |
| ----------------------- | -------------------------------------------------- |
| LCD (ST7789) MOSI/MISO/SCLK/DC/CS/RST | 8 / 9 / 7 / 6 / 12 / 3             |
| micro SD (LCD と SPI 共有) CS         | 10                                  |
| 内部 I2C (RTC/センサー/IOE) SDA/SCL   | 13 / 15                             |
| 内部 I2C 割り込み                     | 14 (本コンポーネントでは未使用)     |
| Grove RED ポート SDA/SCL              | 2 / 1                                |
| Grove BLUE ポート SDA/SCL             | 5 / 4                                |
| ブザー                                | 44                                   |
| RS485 TX/RX/DIR                       | 0 / 39 / 46                          |
| CAN (TWAI) TX/RX                      | 42 / 43                              |
| アラート LED (単色)                   | 21 (GPIO 直結, 本コンポーネントでは未制御)|

## 搭載デバイスと I2C アドレス

すべて内部 I2C バス (SDA=13, SCL=15, 400kHz) に接続されています。

| デバイス      | I2C アドレス | 役割                                             |
| ------------- | :----------: | ------------------------------------------------ |
| PI4IOE5V6408  | 0x43         | IO Expander A: ステータス LED, バックライト, ボタン A/B/C |
| AW9523        | 0x59         | IO Expander B: PLC リレー出力 x4, PLC 入力 x8    |
| LM75B         | 0x48         | 温度センサー                                     |
| INA226        | 0x40         | 電源バス電圧・IO ソケット電流センサー            |
| RX8130CE      | 0x32         | RTC                                               |

## API リファレンス

すべて `components/m5stamplc/include/m5stamplc.h` で宣言されています。

### 初期化

#### `esp_err_t m5stamplc_begin(const m5stamplc_config_t *config)`

M5StamPLC を初期化する。内部 I2C バス、IO Expander A/B、LM75B、INA226、RX8130、
ブザー用 LEDC を初期化し、`config->enable_can` が true なら CAN (TWAI) も初期化する。
起動時に一度だけ呼び出す。

- `config`: 初期化設定。`NULL` を渡すと `M5STAMPLC_CONFIG_DEFAULT()` (CAN無効) が使われる
- 戻り値: `ESP_OK` で成功。個々の周辺デバイスの初期化に失敗してもエラーログを出して
  処理は継続する (どのデバイスが壊れていても他の機能は使えるようにするため)。
  二重に呼び出すと `ESP_ERR_INVALID_STATE` を返す。

```c
typedef struct {
    bool enable_can;             // true で CAN (TWAI) を初期化する
    uint32_t can_baudrate;       // CAN ボーレート [bps] (既定 1000000)

    bool enable_modbus_slave;    // true で Modbus RTU スレーブ (RS485) を初期化する
    uint8_t modbus_slave_id;     // Modbus スレーブアドレス (1-247), 既定 1
    uint32_t modbus_baudrate;    // Modbus (RS485) ボーレート [bps], 既定 115200
} m5stamplc_config_t;

#define M5STAMPLC_CONFIG_DEFAULT() /* enable_can=false, can_baudrate=1000000,
                                       enable_modbus_slave=false, modbus_slave_id=1,
                                       modbus_baudrate=115200 */
```

#### `void m5stamplc_update(void)`

ボタン A/B/C のチャタリング除去と `wasPressed`/`wasReleased` 判定を更新する。
ボタンの edge 検出関数を使う場合はメインループで定期的に (目安 10〜50ms間隔) 呼び出す。

### ステータスライト / LCD バックライト

#### `void m5stamplc_set_status_light(uint8_t r, uint8_t g, uint8_t b)`

本体前面のステータス LED (RGB) を設定する。各色 0=消灯, 非0=点灯 の2値制御
(調光は非対応。ハードウェア的に IO Expander の GPIO で直接駆動しているため)。

- `r`, `g`, `b`: 各色の点灯/消灯

#### `void m5stamplc_set_backlight(bool on)`

LCD バックライトの ON/OFF を切り替える (LCD 自体の描画機能は本コンポーネントの対象外)。

- `on`: `true` で点灯, `false` で消灯

### PLC I/O

#### `bool m5stamplc_read_plc_input(uint8_t channel)`

PLC デジタル入力を読み取る。

- `channel`: 入力チャンネル 0-7
- 戻り値: `true`=Hi, `false`=Lo (`channel` が範囲外の場合も `false`)

#### `bool m5stamplc_read_plc_relay(uint8_t channel)`

PLC リレーの現在の出力状態を読み戻す。

- `channel`: リレーチャンネル 0-3
- 戻り値: `true`=ON, `false`=OFF (`channel` が範囲外の場合も `false`)

#### `void m5stamplc_write_plc_relay(uint8_t channel, bool state)`

PLC リレーを1chずつ設定する。

- `channel`: リレーチャンネル 0-3
- `state`: `true`=ON, `false`=OFF

#### `void m5stamplc_write_plc_all_relay(uint8_t relay_state)`

PLC リレー4ch分を一括設定する。

- `relay_state`: bit0=ch0 ... bit3=ch3 (1=ON, 0=OFF)

### RTC

#### `void m5stamplc_get_rtc_time(struct tm *time)`

RTC (RX8130) から現在時刻を取得する。

- `time`: 取得結果を書き込む `struct tm*` (`NULL` 不可)

#### `void m5stamplc_set_rtc_time(const struct tm *time)`

RTC (RX8130) に時刻を設定する。

- `time`: 設定する時刻。`tm_year` は 1900年基準 (例: 2077年なら `2077 - 1900`)、
  `tm_mon` は 0-11 (`NULL` 不可)

### センサー

#### `float m5stamplc_get_temp(void)`

LM75B の測定温度を取得する。戻り値の単位は `°C`。

#### `float m5stamplc_get_power_voltage(void)`

INA226 で測定した電源バス電圧を取得する。戻り値の単位は `V`。

#### `float m5stamplc_get_io_socket_output_current(void)`

INA226 で測定した右側 IO ソケット出力電流を取得する。戻り値の単位は `A`。
シャント抵抗 0.01Ω・想定最大電流 2.0A で校正済み (Arduino 版と同じ設定)。

### ブザー

#### `void m5stamplc_tone(uint32_t frequency, uint32_t duration_ms)`

ブザーを鳴らす (LEDC PWM, 50%デューティ, 非ブロッキング)。

- `frequency`: 周波数 [Hz]
- `duration_ms`: 鳴動時間 [ms]。`0` を指定すると `m5stamplc_no_tone()` を呼ぶまで鳴り続ける

#### `void m5stamplc_no_tone(void)`

ブザーの鳴動を停止する。

### ボタン

```c
typedef enum {
    M5STAMPLC_BTN_A = 0,
    M5STAMPLC_BTN_B = 1,
    M5STAMPLC_BTN_C = 2,
} m5stamplc_btn_t;
```

#### `bool m5stamplc_btn_is_pressed(m5stamplc_btn_t btn)`

ボタンが現在押されているか (デバウンス済み状態) を返す。

#### `bool m5stamplc_btn_was_pressed(m5stamplc_btn_t btn)`

直前の `m5stamplc_update()` 呼び出しでボタンが押された瞬間だったかを返す
(エッジ検出、次の `m5stamplc_update()` までのみ有効)。

#### `bool m5stamplc_btn_was_released(m5stamplc_btn_t btn)`

直前の `m5stamplc_update()` 呼び出しでボタンが離された瞬間だったかを返す。

### CAN (TWAI)

`m5stamplc_begin()` の `config.enable_can = true` で初期化される。初期化後は
ESP-IDF 標準の `twai_transmit()` / `twai_receive()` (`driver/twai.h`) をそのまま
使用する (Arduino 版の CAN サンプルと同じ使い方)。

### Modbus RTU スレーブ (RS485)

`m5stamplc_begin()` の `config.enable_modbus_slave = true` で初期化される
([espressif/esp-modbus](https://github.com/espressif/esp-modbus) を使用, UART1半二重)。
有効化するとバックグラウンドタスクが自動でレジスタを更新するため、
アプリケーション側からの追加操作は不要 (Arduino 版と同じレジスタマップ)。

**Coils (Read/Write):**

| Address | 内容                  |
| :-----: | --------------------- |
| 0       | PLC リレー ch0 (true/false) |
| 1       | PLC リレー ch1 (true/false) |
| 2       | PLC リレー ch2 (true/false) |
| 3       | PLC リレー ch3 (true/false) |

**Input Registers (Read-only):**

| Address | 内容                                    |
| :-----: | ---------------------------------------- |
| 0-7     | PLC 入力 ch0-7 (true/false) - 8 registers |
| 8-9     | 温度 (FLOAT32) - 2 registers              |
| 10-11   | 電源バス電圧 (FLOAT32) - 2 registers      |
| 12-13   | IO ソケット出力電流 (FLOAT32) - 2 registers |

FLOAT32 は上位16bit・下位16bitの順で2レジスタに格納される (big-endian word order)。

## Arduino 版との対応表

| Arduino 版 (`M5StamPLC.h`)                  | ESP-IDF 版 (本コンポーネント)                        |
| -------------------------------------------- | ----------------------------------------------------- |
| `M5StamPLC.begin()`                          | `m5stamplc_begin(&config)`                             |
| `M5StamPLC.update()`                         | `m5stamplc_update()`                                   |
| `M5StamPLC.setStatusLight(r,g,b)`            | `m5stamplc_set_status_light(r,g,b)`                    |
| `M5StamPLC.setBacklight(on)`                 | `m5stamplc_set_backlight(on)`                          |
| `M5StamPLC.readPlcInput(ch)`                 | `m5stamplc_read_plc_input(ch)`                         |
| `M5StamPLC.readPlcRelay(ch)`                 | `m5stamplc_read_plc_relay(ch)`                         |
| `M5StamPLC.writePlcRelay(ch, state)`         | `m5stamplc_write_plc_relay(ch, state)`                 |
| `M5StamPLC.writePlcAllRelay(state)`          | `m5stamplc_write_plc_all_relay(state)`                 |
| `M5StamPLC.getRtcTime(&tm)`                  | `m5stamplc_get_rtc_time(&tm)`                          |
| `M5StamPLC.setRtcTime(&tm)`                  | `m5stamplc_set_rtc_time(&tm)`                          |
| `M5StamPLC.getTemp()`                        | `m5stamplc_get_temp()`                                 |
| `M5StamPLC.getPowerVoltage()`                | `m5stamplc_get_power_voltage()`                        |
| `M5StamPLC.getIoSocketOutputCurrent()`       | `m5stamplc_get_io_socket_output_current()`             |
| `M5StamPLC.tone(freq, duration)`             | `m5stamplc_tone(freq, duration_ms)`                    |
| `M5StamPLC.noTone()`                         | `m5stamplc_no_tone()`                                  |
| `M5StamPLC.BtnA().isPressed()`               | `m5stamplc_btn_is_pressed(M5STAMPLC_BTN_A)`            |
| `M5StamPLC.BtnA().wasPressed()`              | `m5stamplc_btn_was_pressed(M5STAMPLC_BTN_A)`           |
| `M5StamPLC.BtnA().wasReleased()`             | `m5stamplc_btn_was_released(M5STAMPLC_BTN_A)`          |
| `config.enableCan` / `config.canBaudRate`    | `m5stamplc_config_t.enable_can` / `.can_baudrate`      |
| `twai_transmit()` / `twai_receive()`         | 同じ (`driver/twai.h` は元々 ESP-IDF ネイティブ API)    |
| `config.enableModbusSlave`                   | `m5stamplc_config_t.enable_modbus_slave`               |
| `config.modbusSlaveId` / `config.modbusBaudRate` | `m5stamplc_config_t.modbus_slave_id` / `.modbus_baudrate` |

## 制限事項・未対応機能

以下は Arduino 版ライブラリには含まれますが、本コンポーネントの対象外です。
実装スコープを PLC 本体機能 (I/O・センサー・RTC・ブザー・ステータスライト・CAN) に
絞ることで、依存関係を持たない素の ESP-IDF コンポーネントとして提供しています。
必要な場合は以下の標準 ESP-IDF コンポーネントと組み合わせて追加してください。

- **LCD 描画** (ST7789, `M5STAMPLC_PIN_LCD_*`): [`esp_lcd`](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/lcd/index.html)
  + [LVGL](https://github.com/lvgl/lvgl) 等と組み合わせて実装可能。バックライト制御
  (`m5stamplc_set_backlight()`) のみ本コンポーネントで提供済み。
- **micro SD カード** (`M5STAMPLC_PIN_SD_*`, LCD と SPI バス共有): ESP-IDF 標準の
  `sdspi` ドライバ + `esp_vfs_fat_sdspi_mount()` で追加可能。
- **M5StamPLC-AC / M5StamPLC-IO 拡張モジュール**: それぞれ PI4IOE5V6408 (AC, 外部
  I2C) / 専用 I2C デバイス (IO) を追加で扱う別モジュール。本コンポーネントの
  `m5stamplc_i2c_*` 内部ヘルパーを流用して同様のドライバを追加できます。
- **アラート LED** (`M5STAMPLC_PIN_ALERT_LED` = GPIO21): GPIO 直結の単色 LED のため、
  `gpio_set_level()` で直接制御可能 (専用ラッパーは未提供)。

## ライセンス / 謝辞

MIT License ([LICENSE](LICENSE) を参照)。

このプロジェクトは以下を参考にしています:

- [m5stack/M5StamPLC](https://github.com/m5stack/M5StamPLC) (Arduino 版ライブラリ, レジスタレベルの挙動を参照)
- [m5stack/M5Unified](https://github.com/m5stack/M5Unified) (IO Expander A の PI4IOE5V6408 制御, ボタン配線の参照)
- [M5StamPLC 公式ドキュメント](https://docs.m5stack.com/ja/core/StamPLC) (ピン配置)
- [adafruit/Adafruit_AW9523](https://github.com/adafruit/Adafruit_AW9523) (AW9523 レジスタマップ)
- [jarzebski/Arduino-INA226](https://github.com/jarzebski/Arduino-INA226) (INA226 校正計算)
- [ARMmbed/LM75B](https://github.com/ARMmbed/LM75B) (LM75B 温度変換)
- [alexreinert/piVCCU (rtc-rx8130.c)](https://github.com/alexreinert/piVCCU/blob/master/kernel/rtc-rx8130.c) (RX8130 レジスタマップ)
- [espressif/esp-modbus](https://github.com/espressif/esp-modbus) (Modbus RTU スレーブ実装)
