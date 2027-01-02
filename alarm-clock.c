#include "pico/stdlib.h"

#include "clock_time.h"
#include "hardware_init.h"
#include "holidays_jp.h"
#include "holiday_logic.h"
#include "oled.h"
#include "sht41.h"
#include "wifi_ntp.h"

#include "pico/multicore.h"
#include "pico/time.h"

#include <stdio.h>
#include <stdint.h>

static volatile bool holiday_worker_busy;
static volatile bool holiday_worker_done;
static volatile bool holiday_worker_result;

/*
 * 目的: 祝日取得をCore1へ分離し、時計と温湿度の表示ループを通信待ちで停止させない。
 * 引数: なし。取得年はmulticore FIFO経由で受け取る。
 * 戻り値: 常駐ワーカーのためなし。
 * 処理の先頭: FIFOから取得年を待ち受け、取得中フラグを更新してから通信処理へ入る。
 */
static void holiday_worker(void)
{
    /* 目的: FIFOから取得年を受け取るまでCore1を待機させる。 */
    while (true) {
        int year = (int)multicore_fifo_pop_blocking();
        holiday_worker_busy = true;
        holiday_worker_done = false;
        holiday_worker_result = holidays_jp_refresh(year);
        holiday_worker_done = true;
        holiday_worker_busy = false;
    }
}

/*
 * 目的: 負数を含む温度を小数第1位へ丸め、OLED表示とシリアル出力で同じ整数単位へ揃える。
 * 引数: temperatureはセンサから得た実測温度。
 * 戻り値: 小数第1位へ丸めた温度の10倍。
 * 処理の先頭: 負数でも0.5の丸め方向を揃えるため符号別に補正量を加える。
 */
static int32_t round_temperature_tenths(double temperature)
{
    /* 目的: 正の温度は切り捨てではなく0.5以上を切り上げる。 */
    /* 負数でも切り捨てではなく小数第1位へ丸めるため、符号に応じて0.5を加減する。 */
    if (temperature >= 0.0) {
        return (int32_t)(temperature * 10.0 + 0.5);
    }

    return (int32_t)(temperature * 10.0 - 0.5);
}

/*
 * 目的: センサ、Wi-Fi/NTP、OLED、祝日取得を初期化し、常時表示と定期通信を統合する。
 * 引数: なし。
 * 戻り値: 初期化または致命的な表示処理が失敗した場合は-1。通常は無限ループのため戻らない。
 * 処理の先頭: 標準入出力と共有リソースを先に初期化し、以降の機器と通信処理の基盤を作る。
 */
int main()
{
    stdio_init_all();
    holidays_jp_init();
    static absolute_time_t next_holiday_refresh_at;
    static bool holiday_worker_started;

    /* 他の機器がバスを利用する前に共有I2C0を初期化し、ピン割り当てと初期化順をmainで明示する。 */
    i2c_inst_t *i2c0_bus = hardware_init_i2c0();

    /* OLEDの初期化に失敗した場合は、センサ表示を始めても回復不能なため起動を中止する。 */
    /* 目的: OLED初期化失敗時は表示不能なため起動を中止する。 */
    if (!oled_init(i2c0_bus)) {
        printf("OLED initialization failed\n");
        return -1;
    }

    /* Wi-Fi初期化とSNTP開始を完了させてから接続状態を画面へ出し、時刻取得経路を分離する。 */
    /* 目的: Wi-Fi/NTP基盤初期化失敗時は通信機能なしで起動を中止する。 */
    if (!wifi_ntp_init()) {
        printf("Wi-Fi initialization failed\n");
        return -1;
    }

    oled_clear();
    oled_draw_string(8, 16, "wifi connecting");
    /* 目的: 接続中表示の転送失敗時は画面更新不能として起動を中止する。 */
    if (!oled_display()) {
        printf("Wi-Fi status display failed\n");
        return -1;
    }
    printf("wifi connecting\n");

    /* 目的: センサ、通信、表示、祝日更新を常時周期的に実行する。 */
    while (true) {
        static absolute_time_t next_display_at;
        static bool display_schedule_initialized;
        static uint32_t previous_sync_generation;
        static uint32_t local_seconds;

        if (!display_schedule_initialized) {
            next_display_at = make_timeout_time_ms(1000);
            display_schedule_initialized = true;
        }

        sht41_readings readings;
        char temperature_text[24];
        char humidity_text[24];
        bool sensor_ok = sht41_read(i2c0_bus, &readings);
        bool wifi_connected = wifi_ntp_connect();
        int32_t temperature_tenths = 0;
        int32_t temperature_integer = 0;
        int32_t temperature_fraction = 0;
        wifi_ntp_time ntp_time;
        const bool time_synced = wifi_ntp_get_time(&ntp_time);
        uint64_t utc_microseconds = 0;

        /* 目的: NTP受信時の基準へ現在までの単調経過時間を加算し、表示時刻を算出する。 */
        if (time_synced) {
            const int64_t elapsed_microseconds =
                absolute_time_diff_us(ntp_time.monotonic_at_sync,
                                      get_absolute_time());
            utc_microseconds =
                ntp_time.epoch_microseconds +
                (elapsed_microseconds > 0 ? (uint64_t)elapsed_microseconds : 0ULL);
            local_seconds =
                (uint32_t)clock_time_to_jst(utc_microseconds / 1000000ULL);

            if (ntp_time.generation != previous_sync_generation) {
                previous_sync_generation = ntp_time.generation;
                next_display_at = delayed_by_us(
                    get_absolute_time(),
                    clock_time_microseconds_until_next_second(
                        utc_microseconds));
            }
        }
        clock_time jst;
        char date_text[32];
        char time_text[16];
        char today_text[HOLIDAY_DATE_LENGTH];
        char holiday_text[32];
        char next_holiday_date[HOLIDAY_DATE_LENGTH];
        const char (*holiday_dates)[HOLIDAY_DATE_LENGTH];
        size_t holiday_count = 0;
        bool holiday_available = false;

        oled_clear();

        /* 目的: センサ取得成功時は温湿度を計算して画面へ描画する。 */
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
        /* 目的: センサ取得失敗時はエラー表示を行い、時計表示処理を継続する。 */
        } else {
            oled_draw_string(8, 40, "sensor error");
        }

        /* 目的: 有効なJST時刻がある場合だけ日付・時刻・祝日表示を更新する。 */
        if (time_synced && clock_time_from_epoch(local_seconds, &jst) &&
            clock_time_format_date(&jst, date_text, sizeof(date_text)) &&
            clock_time_format_time(&jst, time_text, sizeof(time_text))) {
            oled_draw_string(8, 0, date_text);
            oled_draw_string(8, 24, time_text);

            snprintf(today_text, sizeof(today_text), "%04d-%02u-%02u",
                     jst.year, jst.month, jst.day);
            holiday_dates = holidays_jp_get_dates(&holiday_count);
            /* 目的: 祝日データがある場合だけ判定表示を生成する。 */
            if (holiday_count > 0) {
                /* 目的: 祝日一致時はholiday表示を選択する。 */
                holiday_available = true;
                if (holiday_is_today(holiday_dates, holiday_count, today_text)) {
                    snprintf(holiday_text, sizeof(holiday_text), "holiday");
                /* 目的: 非祝日時は次祝日までの日数を計算する。 */
                } else {
                    int days = holiday_days_until_next(
                        holiday_dates, holiday_count, today_text,
                        next_holiday_date);
                    /* 目的: 次祝日が得られた場合だけ表示文字列を生成する。 */
                    if (days >= 0) {
                        snprintf(holiday_text, sizeof(holiday_text),
                                 "next holiday: %dd", days);
                    } else {
                        holiday_available = false;
                    }
                }
            }
            /* 目的: 有効な祝日表示がある場合だけ中央行へ描画する。 */
            if (holiday_available) {
                oled_draw_string(8, 8, holiday_text);
            }
        /* 目的: 時刻未取得でもWi-Fi接続中なら同期待ちを表示する。 */
        } else if (wifi_connected) {
            oled_draw_string(8, 0, "time sync");
        /* 目的: Wi-Fi未接続ならエラー表示へ切り替える。 */
        } else {
            oled_draw_string(8, 0, "wifi error");
        }

        /* 目的: 表示転送失敗時は復旧不能として起動ループを終了する。 */
        if (!oled_display()) {
            printf("OLED display failed\n");
            return -1;
        }

        /* 目的: センサ取得成功時は温湿度をシリアルへ出力する。 */
        if (sensor_ok) {
            printf("temperature=%ld.%ldC humidity=%u%%\n",
                   (long)(temperature_tenths / 10),
                   (long)(temperature_tenths < 0 ? -(temperature_tenths % 10)
                                                 : temperature_tenths % 10),
                   (unsigned int)readings.humidity);
        /* 目的: センサ失敗時はシリアルへエラーを出力する。 */
        } else {
            printf("sensor error\n");
        }

        printf("%s\n", time_synced ? "time synchronized" :
                              (wifi_connected ? "time sync" : "wifi error"));

        /* 目的: 時刻同期後だけ祝日取得ワーカーの起動と更新スケジュールを管理する。 */
        if (time_synced && clock_time_from_epoch(local_seconds, &jst)) {
            /* 目的: 祝日ワーカーを一度だけCore1へ起動する。 */
            if (!holiday_worker_started) {
                multicore_launch_core1(holiday_worker);
                holiday_worker_started = true;
            }
            /* 目的: ワーカー完了時だけ取得結果を集計し、次回間隔を決定する。 */
            if (holiday_worker_done) {
                holiday_worker_done = false;
                holiday_dates = holidays_jp_get_dates(&holiday_count);
                next_holiday_date[0] = '\0';
                /* 目的: 保存済み祝日がある場合だけ次祝日を集計する。 */
                if (holiday_count > 0) {
                    holiday_days_until_next(holiday_dates, holiday_count,
                                            today_text, next_holiday_date);
                }
                printf("[holiday] summary: count=%u, next=%s, refresh=%s\n",
                       (unsigned int)holiday_count, next_holiday_date,
                       holiday_worker_result ? "success" : "failed");
                next_holiday_refresh_at =
                    make_timeout_time_ms(holiday_worker_result ? 86400000U
                                                               : 300000U);
            }
            /* 目的: 完了処理で次回時刻を設定した後、空いている場合だけ新規取得を予約する。 */
            if (!holiday_worker_busy && time_reached(next_holiday_refresh_at)) {
                printf("[holiday] scheduling refresh for JST year %d\n", jst.year);
                holiday_worker_busy = true;
                holiday_worker_done = false;
                multicore_fifo_push_blocking(jst.year);
            }
        }

        /* 目的: センサと画面処理の時間を含めても、絶対更新時刻から約1秒間隔を保つ。 */
        sleep_until(next_display_at);
        next_display_at = delayed_by_ms(next_display_at, 1000);
    }
}
