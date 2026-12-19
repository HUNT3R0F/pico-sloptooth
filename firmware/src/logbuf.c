/** PicoLink (lite) - debug-only ring-buffered log + CDC console */
#ifdef PICOLINK_DEBUG_CDC

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "pico/stdlib.h"
#include "pico/bootrom.h"
#include "tusb.h"
#include "logbuf.h"
#include "picolink.h"
#include "hci_bridge.h"

#define LOG_LINE_LEN   72
#define LOG_LINES      64

static char     lines[LOG_LINES][LOG_LINE_LEN];
static uint32_t head;          /* next slot to write            */
static uint32_t total;         /* lines ever written            */
static uint32_t cdc_sent;      /* lines already pushed to CDC   */

void log_init(void) {
    memset(lines, 0, sizeof(lines));
    head = total = cdc_sent = 0;
}

void logf_pl(const char *fmt, ...) {
    char tmp[LOG_LINE_LEN];
    uint32_t ms = to_ms_since_boot(get_absolute_time());
    int n = snprintf(tmp, sizeof(tmp), "[%6lu.%03lu] ",
                     (unsigned long)(ms / 1000), (unsigned long)(ms % 1000));
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(tmp + n, sizeof(tmp) - (size_t)n, fmt, ap);
    va_end(ap);

    /* single-core, no IRQ users of logf_pl: no locking needed */
    strncpy(lines[head], tmp, LOG_LINE_LEN - 1);
    lines[head][LOG_LINE_LEN - 1] = 0;
    head = (head + 1) % LOG_LINES;
    total++;
}

static const char *log_get(uint32_t back) {      /* back: 1 = newest */
    if (back == 0 || back > LOG_LINES || back > total) return NULL;
    return lines[(head + LOG_LINES - back) % LOG_LINES];
}

void log_pump_cdc(void) {
    if (!tud_cdc_connected()) { cdc_sent = total; return; }
    if (total - cdc_sent > LOG_LINES) cdc_sent = total - LOG_LINES;

    while (cdc_sent < total) {
        const char *l = log_get(total - cdc_sent);
        if (!l) { cdc_sent++; continue; }
        if (tud_cdc_write_available() < strlen(l) + 4) break;
        tud_cdc_write_str(l);
        tud_cdc_write_str("\r\n");
        cdc_sent++;
    }
    tud_cdc_write_flush();
}

static void cdc_reply(const char *s) {
    tud_cdc_write_str(s);
    tud_cdc_write_str("\r\n");
    tud_cdc_write_flush();
}

void log_handle_cdc_input(void) {
    static char line[32];
    static uint32_t len;
    while (tud_cdc_available()) {
        char c = (char)tud_cdc_read_char();
        if (c == '\r' || c == '\n') {
            line[len] = 0;
            len = 0;
            if (!line[0]) continue;
            if (!strcasecmp(line, "STATUS")) {
                hci_health_t h = hci_bridge_health();
                char b[160];
                snprintf(b, sizeof(b),
                    "STATUS v%s radio=%s mounted=%d suspended=%d up_pkts=%lu down_pkts=%lu "
                    "drops=%lu resets=%lu", PICOLINK_VERSION,
                    g_pl.radio == RADIO_ON ? "on" : "off",
                    g_pl.usb_mounted, g_pl.usb_suspended,
                    (unsigned long)g_pl.rx_pkts, (unsigned long)g_pl.tx_pkts,
                    (unsigned long)g_pl.drops, (unsigned long)h.resets);
                cdc_reply(b);
            } else if (!strcasecmp(line, "BOOTLOADER")) {
                cdc_reply("rebooting to BOOTSEL");
                sleep_ms(50);
                reset_usb_boot(0, 0);
            } else {
                cdc_reply("commands: STATUS, BOOTLOADER");
            }
        } else if (len < sizeof(line) - 1) {
            line[len++] = c;
        }
    }
}

#endif /* PICOLINK_DEBUG_CDC */
