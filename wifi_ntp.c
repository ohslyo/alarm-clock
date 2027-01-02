#include "wifi_ntp.h"

#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"

#include <stdio.h>

#include "lwip/apps/sntp.h"

#include "wifi_config.h"

#define WIFI_CONNECT_TIMEOUT_MS 1000
#define WIFI_RETRY_INTERVAL_MS 30000

static volatile uint64_t utc_seconds;
static absolute_time_t next_retry_at;

/*
 * 目的: CYW43、STAモード、SNTPを初期化し、時刻同期経路を利用可能にする。
 * 引数: なし。
 * 戻り値: 初期化成功ならtrue、失敗ならfalse。
 * 処理の先頭: Wi-Fiドライバを先に初期化し、SNTPサーバ設定前に通信基盤を確立する。
 */
bool wifi_ntp_init(void)
{
    /* 目的: CYW43初期化失敗時は後続設定へ進まず、呼び出し元へ失敗を伝える。 */
    if (cyw43_arch_init() != 0) {
        return false;
    }

    cyw43_arch_enable_sta_mode();
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, "ntp.nict.jp");
    sntp_init();
    return true;
}

/*
 * 目的: Wi-Fi接続を試行し、失敗時の再試行間隔を制御する。
 * 引数: なし。
 * 戻り値: 接続済みまたは今回の接続試行が成功した場合はtrue。
 * 処理の先頭: リンク状態を確認し、既に接続済みなら通信処理を繰り返さない。
 */
bool wifi_ntp_connect(void)
{
    /* 目的: 接続済みなら追加接続を行わず、既存リンクを利用する。 */
    if (cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA) == CYW43_LINK_UP) {
        return true;
    }

    /* 目的: 再試行間隔内なら接続試行を抑制し、通信負荷を抑える。 */
    if (!time_reached(next_retry_at)) {
        const int link_status =
            cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA);
        printf("Wi-Fi retry waiting, link status: %d\n", link_status);
        return false;
    }

    const int result =
        cyw43_arch_wifi_connect_timeout_ms(WIFI_SSID, WIFI_PASSWORD,
                                            CYW43_AUTH_WPA2_AES_PSK,
                                            WIFI_CONNECT_TIMEOUT_MS);
    const int link_status =
        cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA);
    printf("Wi-Fi connect result: %d, link status: %d\n", result, link_status);
    next_retry_at = make_timeout_time_ms(WIFI_RETRY_INTERVAL_MS);
    return result == 0 && link_status == CYW43_LINK_UP;
}

/*
 * 目的: SNTPから保存したUTCエポック秒を呼び出し側へ渡す。
 * 引数: なし。
 * 戻り値: 取得済みUTCエポック秒。未取得時は0。
 * 処理の先頭: 保存済み共有変数を読み出す。
 */
uint64_t wifi_ntp_get_utc(void)
{
    return utc_seconds;
}

/*
 * 目的: SNTPコールバックで通知されたUTC時刻を共有状態へ保存する。
 * 引数: secondsはSNTPが通知したUTCエポック秒。
 * 戻り値: なし。
 * 処理の先頭: 時刻を更新してからシリアルへ記録し、同期時刻の到達を確認できるようにする。
 */
void wifi_ntp_set_utc(uint64_t seconds)
{
    utc_seconds = seconds;
    printf("SNTP UTC updated: %llu\n", (unsigned long long)seconds);
}
