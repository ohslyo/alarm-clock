#ifndef WIFI_NTP_H
#define WIFI_NTP_H

#include "pico/time.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint64_t epoch_microseconds;
    absolute_time_t monotonic_at_sync;
    uint32_t generation;
} wifi_ntp_time;

/**
 * cyw43_archとlwIP SNTPを初期化する。
 * 引数: なし。
 * 戻り値: 初期化に成功した場合はtrue。
 */
bool wifi_ntp_init(void);

/**
 * 設定済みSSIDとパスワードでWi-Fi接続を試行する。
 * 引数: なし。
 * 戻り値: 接続に成功した場合はtrue。
 */
bool wifi_ntp_connect(void);

/**
 * 最新のSNTP同期基準を返す。
 * 引数: outは同期基準の出力先。
 * 戻り値: 同期済みの場合はtrue。
 */
bool wifi_ntp_get_time(wifi_ntp_time *out);

/**
 * SNTPコールバックからUTCマイクロ秒と受信時の単調時刻を保存する。
 * 引数: utc_secondsはUTCエポック秒、utc_microsecondsは秒内マイクロ秒。
 * 戻り値: なし。
 */
void wifi_ntp_set_utc_microseconds(uint64_t utc_seconds,
                                   uint32_t utc_microseconds);

#endif
