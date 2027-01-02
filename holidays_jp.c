#include "holidays_jp.h"

#include "holiday_logic.h"
#include "root_ca.h"

#include "pico/critical_section.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"

#include "lwip/dns.h"
#include "lwip/altcp.h"
#include "lwip/altcp_tls.h"
#include "lwip/pbuf.h"

#include "mbedtls/ssl.h"

#include <stdio.h>
#include <string.h>

#define HOLIDAY_HOST "holidays-jp.github.io"
#define HOLIDAY_PORT 443
#define HOLIDAY_RESPONSE_SIZE 16384
#define HOLIDAY_FETCH_TIMEOUT_MS 15000

typedef struct {
    struct altcp_pcb *pcb;
    char response[HOLIDAY_RESPONSE_SIZE];
    size_t response_length;
    volatile bool done;
    volatile bool success;
    volatile bool connected;
    volatile bool dns_done;
    int year;
    struct altcp_tls_config *tls_config;
    uint32_t generation;
    volatile bool active;
    ip_addr_t resolved_address;
} holiday_fetch_context;

typedef struct holiday_callback_context {
    holiday_fetch_context *fetch;
    uint32_t generation;
} holiday_callback_context;

static char stored_dates[2][HOLIDAY_MAX_DATES][HOLIDAY_DATE_LENGTH];
static size_t stored_counts[2];
static critical_section_t data_lock;
static holiday_fetch_context fetch_context;
static uint32_t fetch_generation;
static holiday_callback_context dns_callback_contexts[32];
static holiday_callback_context tls_callback_context;

static bool fetch_context_is_current(const holiday_callback_context *callback)
{
    return callback != NULL && callback->fetch == &fetch_context &&
           callback->generation == fetch_context.generation &&
           fetch_context.active;
}

/*
 * 目的: 祝日データの複数コアアクセスを保護するクリティカルセクションを初期化する。
 * 引数: なし。
 * 戻り値: なし。
 * 処理の先頭: 保存済み祝日データを別コアが読んでいる間に上書きしない同期機構を作る。
 */
void holidays_jp_init(void)
{
    critical_section_init(&data_lock);
}

/*
 * 目的: 取得用ALTCP接続とTLS設定を確実に解放する。
 * 引数: contextは解放対象の取得状態。
 * 戻り値: なし。
 * 処理の先頭: コールバックから二重解放されないよう、ポインタを外してからclose/freeを行う。
 */
static void close_fetch(holiday_fetch_context *context)
{
    if (context == NULL) {
        return;
    }
    context->active = false;
    /* 目的: 接続を閉じる前にコールバック引数を外し、同じ接続への後続コールバックを無効化する。 */
    if (context->pcb != NULL) {
        altcp_arg(context->pcb, NULL);
        altcp_close(context->pcb);
        context->pcb = NULL;
    }
    /* 目的: TLS設定を解放し、取得完了後のメモリ保持を防ぐ。 */
    if (context->tls_config != NULL) {
        altcp_tls_free_config(context->tls_config);
        context->tls_config = NULL;
    }
}

/*
 * 目的: HTTPヘッダーとContent-Lengthから本文受信が完了したか判定する。
 * 引数: responseは受信バッファ、lengthは受信済みバイト数。
 * 戻り値: 本文完了なら1、不完全なら0。
 * 処理の先頭: ヘッダー終端を探し、本文長を確認する前にヘッダーが揃ったかを判定する。
 */
static int response_header_complete(const char *response, size_t length)
{
    const char *header_end = strstr(response, "\r\n\r\n");
    char content_length[16];
    const char *length_header;
    long expected;
    size_t i;

    /* 目的: ヘッダー終端がない間は本文長の判定を行わず、不完全応答を待つ。 */
    if (header_end == NULL) {
        return 0;
    }
    /* 目的: Content-Lengthがあれば本文の完全受信を計算し、なければchunk終端を確認する。 */
    length_header = strstr(response, "Content-Length:");
    if (length_header == NULL) {
        return strstr(response, "\r\n0\r\n\r\n") != NULL;
    }
    length_header += strlen("Content-Length:");
    /* 目的: 数値の前の空白を除外し、桁列だけを変換対象にする。 */
    while (*length_header == ' ') {
        length_header++;
    }
    /* 目的: 数値桁だけを固定長バッファへコピーし、桁数超過による溢れを防ぐ。 */
    for (i = 0; i < sizeof(content_length) - 1 && length_header[i] >= '0' &&
                length_header[i] <= '9'; i++) {
        content_length[i] = length_header[i];
    }
    content_length[i] = '\0';
    expected = strtol(content_length, NULL, 10);
    return expected >= 0 &&
           length >= (size_t)(header_end - response + 4 + expected);
}

/*
 * 目的: lwIPの受信コールバックでTLS応答をバッファへ蓄積する。
 * 引数: argは取得状態、pcbは接続、pは受信pbuf、errは接続エラー。
 * 戻り値: lwIPへ受領処理済みであることを示すERR_OK。
 * 処理の先頭: 引数を検証し、無効な取得状態からバッファへ書き込まない。
 */
static err_t holiday_recv(void *arg, struct altcp_pcb *pcb,
                          struct pbuf *p, err_t err)
{
    holiday_callback_context *callback = arg;
    holiday_fetch_context *context;
    size_t available;
    size_t copy_length;

    (void)err;
    /* 目的: コールバック引数が無効なら受領処理を行わずlwIPへ引数エラーを返す。 */
    if (!fetch_context_is_current(callback)) {
        return ERR_ARG;
    }
    context = callback->fetch;
    /* 目的: ピアの正常/異常終了を取得完了へ反映し、受信済み応答の有無で成功判定する。 */
    if (p == NULL) {
        context->done = true;
        context->success = context->response_length > 0;
        return ERR_OK;
    }

    available = HOLIDAY_RESPONSE_SIZE - 1 - context->response_length;
    copy_length = p->tot_len < available ? p->tot_len : available;
    /* 目的: バッファ容量内だけコピーし、応答が大きすぎてもメモリ破壊を防ぐ。 */
    if (copy_length > 0) {
        pbuf_copy_partial(p, context->response + context->response_length,
                          copy_length, 0);
        context->response_length += copy_length;
        context->response[context->response_length] = '\0';
    }
    altcp_recved(pcb, p->tot_len);
    pbuf_free(p);

    /* 目的: 本文受信完了時だけ取得完了へ移行し、後続コールバックを閉じる。 */
    if (response_header_complete(context->response, context->response_length)) {
        context->done = true;
        context->success = true;
    }
    return ERR_OK;
}

/*
 * 目的: TLS接続完了後に年次祝日APIへのHTTPリクエストを送信する。
 * 引数: argは取得状態、pcbはTLS接続、errは接続結果。
 * 戻り値: コールバック処理を受理したことを示すERR_OK。
 * 処理の先頭: 接続エラーを確認し、失敗したTLS接続へリクエストを書かない。
 */
static err_t holiday_connected(void *arg, struct altcp_pcb *pcb, err_t err)
{
    holiday_callback_context *callback = arg;
    holiday_fetch_context *context;
    static const char request_template[] =
        "GET /api/v1/%d/date.json HTTP/1.1\r\n"
        "Host: " HOLIDAY_HOST "\r\n"
        "User-Agent: alarm-clock/1.0\r\n"
        "Connection: close\r\n"
        "Accept: application/json\r\n\r\n";
    char request[320];
    int request_length;

    /* 目的: 無効な取得状態なら接続完了処理を拒否する。 */
    if (!fetch_context_is_current(callback)) {
        return ERR_ARG;
    }
    context = callback->fetch;
    /* 目的: TLS接続失敗を取得失敗へ反映し、リクエスト送信を開始しない。 */
    if (err != ERR_OK) {
        context->done = true;
        context->success = false;
        return ERR_OK;
    }
    context->connected = true;

    request_length = snprintf(request, sizeof(request), request_template,
                              context->year);
    /* 目的: リクエスト生成失敗または切り詰めを検出し、不完全なHTTP要求を送らない。 */
    if (request_length <= 0 || (size_t)request_length >= sizeof(request)) {
        context->done = true;
        return ERR_OK;
    }

    err = altcp_write(pcb, request, (size_t)request_length, TCP_WRITE_FLAG_COPY);
    /* 目的: 書き込み失敗を取得失敗へ反映し、応答待ちのまま停止しない。 */
    if (err != ERR_OK) {
        context->done = true;
        context->success = false;
        return ERR_OK;
    }
    altcp_output(pcb);
    return ERR_OK;
}

/*
 * 目的: lwIPエラーコールバックで取得失敗状態へ遷移する。
 * 引数: argは取得状態、errはlwIPエラー。
 * 戻り値: なし。
 * 処理の先頭: 取得状態を検証し、無効なコールバック引数で共有状態を書き換えない。
 */
static void holiday_err(void *arg, err_t err)
{
    holiday_callback_context *callback = arg;
    holiday_fetch_context *context;
    /* 目的: 無効なコールバック引数なら共有取得状態へ書き込まない。 */
    if (!fetch_context_is_current(callback)) {
        return;
    }
    context = callback->fetch;
    (void)err;
    context->pcb = NULL;
    context->done = true;
    context->success = false;
}

/*
 * 目的: DNS解決後に証明書検証とSNIを設定したTLS接続を開始する。
 * 引数: nameは解決対象ホスト名、ipaddrは解決結果、callback_argは取得状態。
 * 戻り値: なし。
 * 処理の先頭: 解決失敗を確認し、IPアドレスがない状態でTLS設定を作らない。
 */
static void holiday_dns_found(const char *name, const ip_addr_t *ipaddr,
                              void *callback_arg)
{
    holiday_callback_context *dns_callback = callback_arg;
    holiday_fetch_context *context;

    (void)name;
    if (!fetch_context_is_current(dns_callback)) {
        return;
    }
    context = dns_callback->fetch;
    context->dns_done = true;
    /* 目的: DNS失敗を取得失敗へ反映し、未解決アドレスで接続しない。 */
    if (ipaddr == NULL) {
        context->done = true;
        context->success = false;
        return;
    }
    ip_addr_copy(context->resolved_address, *ipaddr);
}

/*
 * 目的: 指定年の祝日APIへDNS/TLS/HTTPで接続し、JSONの日付を抽出する。
 * 引数: yearは取得年、datesは出力先、countは抽出件数の出力先。
 * 戻り値: HTTP成功とJSON抽出が完了した場合はtrue。
 * 処理の先頭: 取得状態を初期化し、前回通信の完了フラグや応答を再利用しない。
 */
static bool fetch_year(int year, char dates[][HOLIDAY_DATE_LENGTH],
                       size_t *count)
{
    absolute_time_t deadline;
    err_t dns_err;
    ip_addr_t address;
    struct altcp_pcb *pcb;
    struct altcp_tls_config *tls_config;
    mbedtls_ssl_context *ssl;
    err_t connect_err;

    memset(&fetch_context, 0, sizeof(fetch_context));
    fetch_context.generation = ++fetch_generation;
    fetch_context.active = true;
    fetch_context.year = year;
    printf("[holiday] Fetch start: year=%d\n", year);
    printf("[holiday] DNS resolving %s\n", HOLIDAY_HOST);

    const uint32_t dns_callback_slot =
        fetch_context.generation % (uint32_t)(sizeof(dns_callback_contexts) /
                                              sizeof(dns_callback_contexts[0]));
    dns_callback_contexts[dns_callback_slot].fetch = &fetch_context;
    dns_callback_contexts[dns_callback_slot].generation =
        fetch_context.generation;

    cyw43_arch_lwip_begin();
    dns_err = dns_gethostbyname(HOLIDAY_HOST, &address, holiday_dns_found,
                                &dns_callback_contexts[dns_callback_slot]);
    cyw43_arch_lwip_end();
    /* 目的: DNSキャッシュ成功時は即座に解決済みアドレスから接続処理へ進む。 */
    if (dns_err == ERR_OK) {
        printf("[holiday] DNS cache hit: %s\n", ipaddr_ntoa(&address));
        ip_addr_copy(fetch_context.resolved_address, address);
        fetch_context.dns_done = true;
    /* 目的: DNS要求失敗時だけ即時falseを返し、非同期解決中は待機する。 */
    } else if (dns_err != ERR_INPROGRESS) {
        printf("[holiday] DNS request failed: %d\n", (int)dns_err);
        fetch_context.active = false;
        return false;
    }

    deadline = make_timeout_time_ms(HOLIDAY_FETCH_TIMEOUT_MS);
    /* 目的: 非同期取得完了またはタイムアウトまでイベント処理を待機する。 */
    while (!fetch_context.dns_done && !time_reached(deadline)) {
        sleep_ms(10);
    }
    /* 目的: DNS完了前に期限切れならタイムアウトとして取得を終了する。 */
    if (!fetch_context.dns_done) {
        printf("[holiday] DNS timeout after %d ms\n",
               HOLIDAY_FETCH_TIMEOUT_MS);
        cyw43_arch_lwip_begin();
        close_fetch(&fetch_context);
        cyw43_arch_lwip_end();
        return false;
    }
    /* 目的: DNSコールバックが失敗を記録した場合はタイムアウトではなく失敗として返す。 */
    if (fetch_context.done && !fetch_context.success) {
        printf("[holiday] DNS failed\n");
        fetch_context.active = false;
        return false;
    }

    /* 目的: DNS完了後にワーカー側へ切り替え、コールバック内で重いTLS処理を行わない。 */
    printf("[holiday] DNS resolved: stage complete\n");
    if (ip_addr_isany(&fetch_context.resolved_address)) {
        printf("[holiday] DNS failed: no resolved address\n");
        fetch_context.active = false;
        return false;
    }

    /* 目的: ワーカー側で証明書とPEMを読み込むTLS設定を作成する。 */
    printf("[holiday] TLS configuration: creating\n");
    cyw43_arch_lwip_begin();
    tls_config = altcp_tls_create_config_client(root_ca_pem,
                                               sizeof(root_ca_pem));
    cyw43_arch_lwip_end();
    if (tls_config == NULL) {
        printf("[holiday] TLS configuration failed\n");
        fetch_context.active = false;
        return false;
    }
    printf("[holiday] TLS configuration: created\n");

    /* 目的: TLS設定に接続先アドレスを紐付け、SNIとコールバックを設定する。 */
    cyw43_arch_lwip_begin();
    pcb = altcp_tls_new(tls_config, IP_GET_TYPE(&fetch_context.resolved_address));
    cyw43_arch_lwip_end();
    if (pcb == NULL) {
        printf("[holiday] TLS PCB allocation failed\n");
        cyw43_arch_lwip_begin();
        altcp_tls_free_config(tls_config);
        cyw43_arch_lwip_end();
        fetch_context.active = false;
        return false;
    }
    tls_callback_context.fetch = &fetch_context;
    tls_callback_context.generation = fetch_context.generation;
    fetch_context.pcb = pcb;
    fetch_context.tls_config = tls_config;
    cyw43_arch_lwip_begin();
    altcp_arg(pcb, &tls_callback_context);
    altcp_recv(pcb, holiday_recv);
    altcp_err(pcb, holiday_err);
    ssl = altcp_tls_context(pcb);
    const bool sni_ok = ssl != NULL &&
                        mbedtls_ssl_set_hostname(ssl, HOLIDAY_HOST) == 0;
    if (sni_ok) {
        connect_err = altcp_connect(pcb, &fetch_context.resolved_address,
                                    HOLIDAY_PORT, holiday_connected);
    } else {
        connect_err = ERR_ARG;
    }
    cyw43_arch_lwip_end();
    if (!sni_ok) {
        printf("[holiday] TLS SNI configuration failed\n");
        cyw43_arch_lwip_begin();
        close_fetch(&fetch_context);
        cyw43_arch_lwip_end();
        return false;
    }
    printf("[holiday] TLS SNI: configured\n");
    if (connect_err != ERR_OK) {
        printf("[holiday] TLS connect start failed: %d\n", (int)connect_err);
        fetch_context.done = true;
        fetch_context.success = false;
        cyw43_arch_lwip_begin();
        close_fetch(&fetch_context);
        cyw43_arch_lwip_end();
        return false;
    }
    printf("[holiday] TLS connect: started\n");

    deadline = make_timeout_time_ms(HOLIDAY_FETCH_TIMEOUT_MS);
    while (!fetch_context.done && !time_reached(deadline)) {
        sleep_ms(10);
    }
    if (!fetch_context.done) {
        printf("[holiday] Fetch timeout after TLS connect: %d ms\n",
               HOLIDAY_FETCH_TIMEOUT_MS);
        cyw43_arch_lwip_begin();
        close_fetch(&fetch_context);
        cyw43_arch_lwip_end();
        return false;
    }
    cyw43_arch_lwip_begin();
    close_fetch(&fetch_context);
    cyw43_arch_lwip_end();
    /* 目的: HTTP/TLS段階の成功フラグを先に確認し、段階別エラーを区別する。 */
    if (!fetch_context.success) {
        printf("[holiday] Fetch failed: year=%d, HTTP/TLS stage did not complete\n", year);
        return false;
    }
    /* 目的: HTTP 200以外を祝日データとして解析せず、ステータス失敗を記録する。 */
    if (strncmp(fetch_context.response, "HTTP/1.1 200", 12) != 0) {
        printf("[holiday] Fetch failed: year=%d, HTTP status not 200\n", year);
        return false;
    }

    /* 目的: JSON抽出失敗時に後続処理へ進まず、取得失敗として扱う。 */
    if (!holiday_extract_dates(fetch_context.response,
                               fetch_context.response_length,
                               dates, HOLIDAY_MAX_DATES, count)) {
        printf("[holiday] JSON parsing failed: year=%d\n", year);
        return false;
    }
    printf("[holiday] Fetch success: year=%d, dates=%u\n",
           year, (unsigned int)*count);
    return true;
}

/*
 * 目的: 当年と翌年を取得し、成功した年だけ既存祝日データへ反映する。
 * 引数: current_yearは現在の年。
 * 戻り値: 当年と翌年の取得が両方成功した場合はtrue。
 * 処理の先頭: 当年と翌年を明示した更新開始ログを出し、通信範囲を追跡可能にする。
 */
bool holidays_jp_refresh(int current_year)
{
    char fetched[HOLIDAY_MAX_DATES][HOLIDAY_DATE_LENGTH];
    size_t count;
    bool current_success;
    bool next_success;

    printf("[holiday] Refresh start: current=%d, next=%d\n",
           current_year, current_year + 1);
    current_success = fetch_year(current_year, fetched, &count);
    /* 目的: 当年取得成功時だけ同期して保存し、失敗時の旧データを上書きしない。 */
    if (current_success) {
        critical_section_enter_blocking(&data_lock);
        memcpy(stored_dates[0], fetched,
               count * sizeof(fetched[0]));
        stored_counts[0] = count;
        critical_section_exit(&data_lock);
    }

    next_success = fetch_year(current_year + 1, fetched, &count);
    /* 目的: 翌年取得成功時だけ同期して保存し、失敗時の旧データを保持する。 */
    if (next_success) {
        critical_section_enter_blocking(&data_lock);
        memcpy(stored_dates[1], fetched,
               count * sizeof(fetched[0]));
        stored_counts[1] = count;
        critical_section_exit(&data_lock);
    }

    printf("[holiday] Refresh complete: current=%s, next=%s\n",
           current_success ? "success" : "failed",
           next_success ? "success" : "failed");
    return current_success && next_success;
}

/*
 * 目的: 当年と翌年の保存済み祝日を結合した読み取り用配列を返す。
 * 引数: countは結合件数の出力先。NULLの場合は件数を返さない。
 * 戻り値: 結合済み祝日配列へのポインタ。
 * 処理の先頭: クリティカルセクションを取得し、別コア更新中の不完全な配列を読まない。
 */
const char (*holidays_jp_get_dates(size_t *count))[HOLIDAY_DATE_LENGTH]
{
    static char combined[HOLIDAY_MAX_DATES * 2][HOLIDAY_DATE_LENGTH];
    size_t total;
    size_t i;

    critical_section_enter_blocking(&data_lock);
    /* 目的: 件数出力先が指定された場合だけゼロで初期化する。 */
    if (count != NULL) {
        *count = 0;
    }
    total = stored_counts[0] + stored_counts[1];
    /* 目的: 結合件数を配列上限へ制限し、読み取り配列の溢れを防ぐ。 */
    if (total > HOLIDAY_MAX_DATES * 2) {
        total = HOLIDAY_MAX_DATES * 2;
    }
    /* 目的: 当年データを結合配列の先頭へコピーする。 */
    for (i = 0; i < stored_counts[0] && i < HOLIDAY_MAX_DATES; i++) {
        memcpy(combined[i], stored_dates[0][i], HOLIDAY_DATE_LENGTH);
    }
    /* 目的: 翌年データを当年データの直後へコピーする。 */
    for (; i < total; i++) {
        memcpy(combined[i], stored_dates[1][i - stored_counts[0]],
               HOLIDAY_DATE_LENGTH);
    }
    /* 目的: 結合件数を呼び出し側へ返し、配列の有効範囲を明示する。 */
    if (count != NULL) {
        *count = total;
    }
    critical_section_exit(&data_lock);
    return combined;
}
