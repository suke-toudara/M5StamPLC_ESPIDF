/*
 * M5StamPLC ESP-IDF component デモアプリ
 *
 * リレー4chのトグル、8ch入力の読み取り、温度/電源電圧/電流の表示、
 * RTC時刻表示、ボタン操作でのブザー鳴動、ステータスライトの色変化を
 * 一通り確認できる。
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "m5stamplc.h"

static const char *TAG = "main";

void app_main(void)
{
    m5stamplc_config_t config = M5STAMPLC_CONFIG_DEFAULT();
    /* CAN を使う場合は以下を有効化する
     * config.enable_can   = true;
     * config.can_baudrate = 1000000;
     */

    /* Modbus RTU スレーブ (RS485) を使う場合は以下を有効化する
     * config.enable_modbus_slave = true;
     * config.modbus_slave_id     = 1;
     * config.modbus_baudrate     = 115200;
     */

    esp_err_t err = m5stamplc_begin(&config);
    if (err != ESP_OK) {
        printf("[%s] m5stamplc_begin failed: %s\n", TAG, esp_err_to_name(err));
    }

    /* RTC の初期値がおかしい場合はここで一度だけ設定する例
     * struct tm t = {
     *     .tm_year = 2077 - 1900, .tm_mon = 3 - 1, .tm_mday = 7,
     *     .tm_hour = 11, .tm_min = 45, .tm_sec = 14,
     * };
     * m5stamplc_set_rtc_time(&t);
     */

    bool relay_state = false;
    int loop_count   = 0;

    while (1) {
        m5stamplc_update();

        /* ボタンでブザーを鳴らす + ステータスライト色変更 */
        if (m5stamplc_btn_was_pressed(M5STAMPLC_BTN_A)) {
            m5stamplc_tone(523, 100);
            m5stamplc_set_status_light(1, 0, 0);
        }
        if (m5stamplc_btn_was_pressed(M5STAMPLC_BTN_B)) {
            m5stamplc_tone(659, 100);
            m5stamplc_set_status_light(0, 1, 0);
        }
        if (m5stamplc_btn_was_pressed(M5STAMPLC_BTN_C)) {
            m5stamplc_tone(880, 100);
            m5stamplc_set_status_light(0, 0, 1);
        }

        /* 1秒ごとにセンサー値と入力状態を表示し、リレーをトグルする */
        if (++loop_count >= 20) {
            loop_count = 0;

            struct tm time = {0};
            m5stamplc_get_rtc_time(&time);
            printf("Time : %04d/%02d/%02d %02d:%02d:%02d\n", time.tm_year + 1900, time.tm_mon + 1, time.tm_mday,
                   time.tm_hour, time.tm_min, time.tm_sec);
            printf("Temp : %.2f degC\n", m5stamplc_get_temp());
            printf("Power: %.2f V\n", m5stamplc_get_power_voltage());
            printf("Curr : %.3f A\n", m5stamplc_get_io_socket_output_current());

            printf("Input:");
            for (int i = 0; i < 8; i++) {
                printf(" %d", m5stamplc_read_plc_input(i));
            }
            printf("\n");

            relay_state = !relay_state;
            for (int i = 0; i < 4; i++) {
                m5stamplc_write_plc_relay(i, relay_state);
            }
            printf("Relay: %s\n\n", relay_state ? "ON" : "OFF");
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
