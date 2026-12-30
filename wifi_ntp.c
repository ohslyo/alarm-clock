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

bool wifi_ntp_init(void)
{
    if (cyw43_arch_init() != 0) {
        return false;
    }

    cyw43_arch_enable_sta_mode();
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, "ntp.nict.jp");
    sntp_init();
    return true;
}

bool wifi_ntp_connect(void)
{
    if (cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA) == CYW43_LINK_UP) {
        return true;
    }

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

uint64_t wifi_ntp_get_utc(void)
{
    return utc_seconds;
}

void wifi_ntp_set_utc(uint64_t seconds)
{
    utc_seconds = seconds;
    printf("SNTP UTC updated: %llu\n", (unsigned long long)seconds);
}
