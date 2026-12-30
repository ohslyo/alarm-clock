#include "pico/stdlib.h"

#include "clock_time.h"
#include "hardware_init.h"
#include "oled.h"
#include "sht41.h"
#include "wifi_ntp.h"

#include <stdio.h>
#include <stdint.h>

static int32_t round_temperature_tenths(double temperature)
{
    /* 負数でも切り捨てではなく小数第1位へ丸めるため、符号に応じて0.5を加減する。 */
    if (temperature >= 0.0) {
        return (int32_t)(temperature * 10.0 + 0.5);
    }

    return (int32_t)(temperature * 10.0 - 0.5);
}

int main()
{
    stdio_init_all();

    /* 他の機器がバスを利用する前に共有I2C0を初期化し、ピン割り当てと初期化順をmainで明示する。 */
    i2c_inst_t *i2c0_bus = hardware_init_i2c0();

    /* OLEDの初期化に失敗した場合は、センサ表示を始めても回復不能なため起動を中止する。 */
    if (!oled_init(i2c0_bus)) {
        printf("OLED initialization failed\n");
        return -1;
    }

    /* Wi-Fi初期化とSNTP開始を完了させてから接続状態を画面へ出し、時刻取得経路を分離する。 */
    if (!wifi_ntp_init()) {
        printf("Wi-Fi initialization failed\n");
        return -1;
    }

    oled_clear();
    oled_draw_string(8, 16, "wifi connecting");
    if (!oled_display()) {
        printf("Wi-Fi status display failed\n");
        return -1;
    }
    printf("wifi connecting\n");

    while (true) {
        sht41_readings readings;
        char temperature_text[24];
        char humidity_text[24];
        bool sensor_ok = sht41_read(i2c0_bus, &readings);
        bool wifi_connected = wifi_ntp_connect();
        int32_t temperature_tenths = 0;
        int32_t temperature_integer = 0;
        int32_t temperature_fraction = 0;
        uint64_t utc = wifi_ntp_get_utc();
        static uint64_t previous_utc;
        static uint32_t local_seconds;

        if (utc != 0) {
            if (utc != previous_utc) {
                previous_utc = utc;
                local_seconds = (uint32_t)(utc + 32400ULL);
            } else {
                local_seconds += 1U;
            }
        }
        clock_time jst;
        char date_text[32];
        char time_text[16];

        oled_clear();

        if (sensor_ok) {
            temperature_tenths = round_temperature_tenths(readings.temperature);
            temperature_integer = temperature_tenths / 10;
            temperature_fraction =
                temperature_tenths < 0 ? -(temperature_tenths % 10) : temperature_tenths % 10;

            snprintf(temperature_text, sizeof(temperature_text), "%ld.%ldC",
                     (long)temperature_integer, (long)temperature_fraction);
            snprintf(humidity_text, sizeof(humidity_text), "%u%%", (unsigned int)readings.humidity);

            oled_draw_string(8, 40, temperature_text);
            oled_draw_string(70, 40, humidity_text);
        } else {
            oled_draw_string(8, 40, "sensor error");
        }

        if (utc != 0 && clock_time_from_epoch(local_seconds, &jst) &&
            clock_time_format_date(&jst, date_text, sizeof(date_text)) &&
            clock_time_format_time(&jst, time_text, sizeof(time_text))) {
            oled_draw_string(8, 0, date_text);
            oled_draw_string(8, 16, time_text);
        } else if (wifi_connected) {
            oled_draw_string(8, 0, "time sync");
        } else {
            oled_draw_string(8, 0, "wifi error");
        }

        if (!oled_display()) {
            printf("OLED display failed\n");
            return -1;
        }

        if (sensor_ok) {
            printf("temperature=%ld.%ldC humidity=%u%%\n",
                   (long)(temperature_tenths / 10),
                   (long)(temperature_tenths < 0 ? -(temperature_tenths % 10)
                                                 : temperature_tenths % 10),
                   (unsigned int)readings.humidity);
        } else {
            printf("sensor error\n");
        }

        printf("%s\n", utc != 0 ? "time synchronized" :
                              (wifi_connected ? "time sync" : "wifi error"));

        /* 接続試行を約1秒ごとに繰り返しつつ、センサと画面更新を停止させない。 */
        sleep_ms(1000);
    }
}
