/**
 * PicoLink (lite) - transparent HCI bridge: CYW43439 radio <-> USB BTH class
 *
 * The Pico does no Bluetooth processing; it only moves HCI packets between
 * the controller and the host's own Bluetooth stack.
 */
#include <string.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "cyw43.h"
#include "tusb.h"
#include "picolink.h"
#include "hci_bridge.h"
#include "bth_sco.h"
#include "logbuf.h"

#define HDR 4
#define H4_CMD  0x01
#define H4_ACL  0x02
#define H4_SCO  0x03
#define H4_EVT  0x04

#define RX_BUF_SZ (HDR + 4 + 1024)
static __attribute__((aligned(4))) uint8_t rx_buf[RX_BUF_SZ];
static __attribute__((aligned(4))) uint8_t evt_buf[2 + 255];
static __attribute__((aligned(4))) uint8_t acl_buf[4 + 1021];
static __attribute__((aligned(4))) uint8_t sco_buf[3 + 255];
static __attribute__((aligned(4))) uint8_t tx_buf[HDR + 4 + 1024];

/* "a USB transfer is in flight on this endpoint" flags (cleared by the
 * completion callbacks, or by hci_bridge_usb_reset() when the bus resets) */
static volatile bool evt_busy, acl_busy, sco_busy;
static uint32_t evt_since, acl_since, sco_since;     /* when each was armed */
static volatile bool flush_pending;                  /* discard stale controller data */
static volatile bool bt_work;
static bool hci_up;

#define BUSY_TIMEOUT_MS         1000  /* a lane busy this long (host awake) is stuck */
#define RD_ERR_FAULT              16  /* consecutive read errors before an HCI reset */
#define WR_ERR_FAULT               8
#define RECOVER_BACKOFF_MS      3000

static hci_health_t health;
static absolute_time_t next_recover;

static inline uint32_t now_ms(void) { return to_ms_since_boot(get_absolute_time()); }

void cyw43_bluetooth_hci_process(void) { bt_work = true; }

/* satisfy references from the cyw43 arch glue; we run no BTstack */
#include "pico/async_context.h"
bool btstack_cyw43_init(async_context_t *context)   { (void)context; return true; }
void btstack_cyw43_deinit(async_context_t *context) { (void)context; }

bool hci_bridge_init(void) {
    int err = cyw43_bluetooth_hci_init();
    if (err) { logf_pl("BT core init failed (%d)", err); return false; }
    hci_up = true;
    bt_work = true;
    memset(&health, 0, sizeof(health));
    logf_pl("BT radio up (CYW43439)");
    return true;
}

/* ---- host session boundaries -------------------------------------------- */

/* Throw away whatever the controller queued before the host (re)attached, so
 * the new host session starts with a clean event stream. */
static void flush_controller_queue(void) {
    flush_pending = false;
    for (int i = 0; i < 64; i++) {
        uint32_t len = 0;
        CYW43_THREAD_ENTER
        int err = cyw43_bluetooth_hci_read(rx_buf, sizeof(rx_buf), &len);
        CYW43_THREAD_EXIT
        if (err || len <= HDR) break;
        g_pl.drops++;
    }
    bt_work = true;
}

void hci_bridge_usb_reset(void) {
    evt_busy = acl_busy = sco_busy = false;
    flush_pending = true;
    /* A bus reset wakes the bus, but TinyUSB sends no "resume" callback for
     * it, so don't keep believing we are suspended. */
    g_pl.usb_suspended = false;
}

/* ---- host -> controller ------------------------------------------------- */

static void fwd_to_radio(uint8_t h4type, const void *data, size_t len) {
    if (!hci_up) return;
    if (len > sizeof(tx_buf) - HDR) { g_pl.drops++; return; }
    /* the host's first packet of a new session must not be answered with
     * stale data from the previous one */
    if (flush_pending) flush_controller_queue();

    memset(tx_buf, 0, HDR);
    tx_buf[3] = h4type;
    memcpy(tx_buf + HDR, data, len);
    CYW43_THREAD_ENTER
    int err = cyw43_bluetooth_hci_write(tx_buf, len + HDR);
    CYW43_THREAD_EXIT
    if (err) {
        g_pl.drops++;
        health.wr_errors++;
        logf_pl("HCI wr err %d (%lu)", err, (unsigned long)health.wr_errors);
        return;
    }
    health.wr_errors = 0;
    g_pl.rx_pkts++;
    g_pl.rx_bytes += (uint32_t)len;
}

void tud_bt_hci_cmd_cb(void *hci_cmd, size_t cmd_len) { fwd_to_radio(H4_CMD, hci_cmd, cmd_len); }
void tud_bt_acl_data_received_cb(void *acl_data, uint16_t data_len) { fwd_to_radio(H4_ACL, acl_data, data_len); }
void tud_bt_event_sent_cb(uint16_t sent_bytes) { (void)sent_bytes; evt_busy = false; }
void tud_bt_acl_data_sent_cb(uint16_t sent_bytes) { (void)sent_bytes; acl_busy = false; }

/* SCO (headset / hands-free voice) */
void tud_bt_sco_data_received_cb(void *data, uint16_t len) { fwd_to_radio(H4_SCO, data, len); }
void tud_bt_sco_data_sent_cb(uint16_t sent_bytes) { (void)sent_bytes; sco_busy = false; }
void tud_bt_sco_alt_changed_cb(uint8_t alt) {
    (void)alt;
    sco_busy = false;
    logf_pl(alt ? "SCO voice channel open (alt %u)" : "SCO voice channel closed", alt);
}

/* Called by the class driver when the USB bus is reset (TinyUSB drops all
 * in-flight transfers silently in that case). */
void tud_bt_reset_cb(void) { hci_bridge_usb_reset(); }

/* ---- controller -> host ------------------------------------------------- */

/* A lane that stays busy while the host is awake means its completion was
 * lost; free it instead of wedging forever. While the host is suspended a
 * pending transfer is legitimate (it completes after resume). */
static void expire_stale_lanes(void) {
    if (g_pl.usb_suspended) return;
    uint32_t now = now_ms();
    if (evt_busy && now - evt_since > BUSY_TIMEOUT_MS) { evt_busy = false; g_pl.drops++; logf_pl("event lane stuck - freed"); }
    if (acl_busy && now - acl_since > BUSY_TIMEOUT_MS) { acl_busy = false; g_pl.drops++; logf_pl("ACL lane stuck - freed"); }
    if (sco_busy && now - sco_since > BUSY_TIMEOUT_MS) { sco_busy = false; g_pl.drops++; }
}

/* wait briefly for a busy lane; never while the host is suspended */
static bool lane_ready(volatile bool *busy) {
    if (!*busy) return true;
    if (g_pl.usb_suspended) return false;
    absolute_time_t dl = make_timeout_time_ms(50);
    while (*busy && !time_reached(dl)) { tud_task(); }
    return !*busy;
}

void hci_bridge_task(void) {
    if (!hci_up) return;
    if (flush_pending) flush_controller_queue();
    if (!tud_mounted()) return;
    expire_stale_lanes();
    if (evt_busy && acl_busy) return;

    for (int budget = 0; budget < 8; budget++) {
        if (!bt_work) break;
        uint32_t len = 0;
        CYW43_THREAD_ENTER
        int err = cyw43_bluetooth_hci_read(rx_buf, sizeof(rx_buf), &len);
        CYW43_THREAD_EXIT
        if (err) { health.rd_errors++; bt_work = false; break; }
        if (len <= HDR) { bt_work = false; break; }
        health.rd_errors = 0;

        uint8_t  type = rx_buf[3];
        uint8_t *pkt  = &rx_buf[HDR];
        uint16_t plen = (uint16_t)(len - HDR);

        if (type == H4_EVT) {
            if (plen > sizeof(evt_buf) || !lane_ready(&evt_busy)) { g_pl.drops++; continue; }
            memcpy(evt_buf, pkt, plen);
            evt_busy = true;
            evt_since = now_ms();
            if (!tud_bt_event_send(evt_buf, plen)) { evt_busy = false; g_pl.drops++; }
            else { g_pl.tx_pkts++; g_pl.tx_bytes += plen; }
        } else if (type == H4_ACL) {
            if (plen > sizeof(acl_buf) || !lane_ready(&acl_busy)) { g_pl.drops++; continue; }
            memcpy(acl_buf, pkt, plen);
            acl_busy = true;
            acl_since = now_ms();
            if (!tud_bt_acl_data_send(acl_buf, plen)) { acl_busy = false; g_pl.drops++; }
            else { g_pl.tx_pkts++; g_pl.tx_bytes += plen; }
        } else if (type == H4_SCO) {
            /* voice is realtime: drop rather than stall if the host lane is busy */
            if (tud_bt_sco_alt() == 0 || plen > sizeof(sco_buf) || sco_busy) { g_pl.drops++; continue; }
            memcpy(sco_buf, pkt, plen);
            sco_busy = true;
            sco_since = now_ms();
            if (!tud_bt_sco_data_send(sco_buf, plen)) { sco_busy = false; g_pl.drops++; }
            else { g_pl.tx_pkts++; g_pl.tx_bytes += plen; }
        } else {
            g_pl.drops++;
        }
    }
}

/* ---- bus-error recovery -------------------------------------------------- */
/* Only real SPI/bus errors trigger a recovery. Silence from the controller is
 * NOT treated as a fault: an idle radio legitimately says nothing for long
 * periods (e.g. while the PC sleeps), and resetting the controller behind the
 * host's back leaves the host's driver out of sync with it. */

hci_health_t hci_bridge_health(void) { return health; }

static void soft_reset_controller(void) {
    uint8_t rst[HDR + 3] = {0};
    rst[3] = H4_CMD;
    rst[4] = 0x03; rst[5] = 0x0C; rst[6] = 0x00;   /* HCI_Reset (OGF 3, OCF 3) */
    CYW43_THREAD_ENTER
    cyw43_bluetooth_hci_write(rst, sizeof(rst));
    CYW43_THREAD_EXIT
    health.resets++;
    logf_pl("BT bus fault: HCI reset #%lu", (unsigned long)health.resets);
}

void hci_bridge_watchdog(void) {
    if (!hci_up || g_pl.usb_suspended) return;
    if (!time_reached(next_recover)) return;

    bool bad = health.rd_errors >= RD_ERR_FAULT || health.wr_errors >= WR_ERR_FAULT;
    if (!bad) {
        if (health.faulted) { health.faulted = false; logf_pl("BT recovered"); }
        return;
    }
    health.faulted = true;
    logf_pl("BT fault: rd_err %lu wr_err %lu",
            (unsigned long)health.rd_errors, (unsigned long)health.wr_errors);
    soft_reset_controller();
    health.rd_errors = 0;
    health.wr_errors = 0;
    next_recover = make_timeout_time_ms(RECOVER_BACKOFF_MS);
}
