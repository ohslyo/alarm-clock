#ifndef WIFI_NTP_H
#define WIFI_NTP_H

#include <stdbool.h>
#include <stdint.h>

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
 * SNTPが取得したUTCエポック秒を返す。
 * 引数: なし。
 * 戻り値: SNTP取得済みUTCエポック秒。
 */
uint64_t wifi_ntp_get_utc(void);

/**
 * SNTPコールバックからUTCエポック秒を保存する。
 * 引数: utc_secondsはSNTPが通知したUTCエポック秒。
 * 戻り値: なし。
 */
void wifi_ntp_set_utc(uint64_t utc_seconds);

#endif
