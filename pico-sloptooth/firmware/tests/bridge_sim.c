/*
 * Host-side simulation of the HCI bridge (no hardware needed).
 * Build/run: see run_tests.sh
 * It replays the USB sleep/wake sequence that made Windows report Code 43.
 */
#include <stdio.h>
#include <string.h>
#include "picolink.h"
#include "hci_bridge.h"
#include "cyw43.h"

picolink_state_t g_pl;
uint64_t sim_now_ms;

/* ---- fake controller: a queue of H4-framed packets (4-byte pad + type) ---- */
static uint8_t q[256][16]; static int qlen[256]; static int qh, qt;
static int cmds_written;
static void ctrl_push_event(uint8_t tag) {
    memset(q[qt], 0, 16); q[qt][3] = 0x04; q[qt][4] = 0x3E; q[qt][5] = 1; q[qt][6] = tag;
    qlen[qt] = 4 + 3; qt = (qt + 1) % 256;
    cyw43_bluetooth_hci_process();
}
int cyw43_bluetooth_hci_init(void) { return 0; }
int cyw43_bluetooth_hci_read(uint8_t *b, uint32_t max, uint32_t *len) {
    (void)max;
    if (qh == qt) { *len = 0; return 0; }
    memcpy(b, q[qh], 16); *len = (uint32_t)qlen[qh]; qh = (qh + 1) % 256; return 0;
}
int cyw43_bluetooth_hci_write(uint8_t *b, size_t len) { (void)b; (void)len; cmds_written++; return 0; }

/* ---- fake USB device: one interrupt-IN lane that only completes when the host polls ---- */
static bool mounted = true, ep_pending;
static int delivered; static uint8_t last_tag;
bool tud_mounted(void) { return mounted; }
void tud_task(void) { sim_now_ms++; }            /* time advances while we wait */
bool tud_bt_event_send(void *e, uint16_t n) {
    if (ep_pending) return false;
    ep_pending = true; last_tag = ((uint8_t *)e)[2]; (void)n; return true;
}
bool tud_bt_acl_data_send(void *e, uint16_t n) { (void)e; (void)n; return true; }
bool tud_bt_sco_data_send(void *e, uint16_t n) { (void)e; (void)n; return true; }
uint8_t tud_bt_sco_alt(void) { return 0; }
void tud_bt_event_sent_cb(uint16_t n);
static void host_polls(void) {                   /* Windows reads the pending interrupt transfer */
    if (ep_pending) { ep_pending = false; delivered++; tud_bt_event_sent_cb(0); }
}
void tud_bt_reset_cb(void);
static void bus_reset(void) { ep_pending = false; /* in-flight transfer vanishes, NO callback */ tud_bt_reset_cb(); }

static int fails;
#define CHECK(c, msg) do { printf("  [%s] %s\n", (c) ? "PASS" : "FAIL", msg); if (!(c)) fails++; } while (0)
static void spin(int n) { for (int i = 0; i < n; i++) { hci_bridge_task(); hci_bridge_watchdog(); sim_now_ms += 10; } }

int main(void) {
    hci_bridge_init();
    cyw43_bluetooth_hci_process();

    printf("Scenario 1: event in flight when PC sleeps, bus is RESET on wake\n");
    g_pl.usb_mounted = true;
    ctrl_push_event(1); spin(2); CHECK(ep_pending, "event handed to USB, waiting for host to poll");
    g_pl.usb_suspended = true;                    /* PC goes to sleep: host stops polling */
    spin(50);
    ctrl_push_event(2); spin(5);
    CHECK(ep_pending && delivered == 0, "while suspended nothing is lost to a busy-wait (events dropped quickly)");
    bus_reset();                                  /* Windows resets the port on wake */
    g_pl.usb_suspended = false; mounted = true;
    spin(1);                                      /* main loop runs: stale data flushed */
    ctrl_push_event(3); spin(3);
    CHECK(ep_pending && last_tag == 3, "after bus reset the next event reaches the USB endpoint (lane not stuck)");
    host_polls();
    CHECK(delivered == 1, "host receives it");

    printf("Scenario 2: stale controller data is discarded for the new host session\n");
    ctrl_push_event(10); ctrl_push_event(11); ctrl_push_event(12);   /* queued during sleep */
    bus_reset();
    uint8_t cmd[3] = {0x03, 0x0C, 0x00};
    extern void tud_bt_hci_cmd_cb(void *, size_t);
    tud_bt_hci_cmd_cb(cmd, 3);                    /* host's first command: HCI_Reset */
    ctrl_push_event(99);                          /* the real response */
    spin(3);
    CHECK(ep_pending && last_tag == 99, "first event the host sees is the answer to its own command, not stale data");
    host_polls();

    printf("Scenario 3: long idle (PC asleep 10 min) must not make the dongle reset the radio\n");
    int before = cmds_written;
    sim_now_ms += 1; spin(60000);                 /* ~10 minutes in 10 ms steps */
    hci_health_t h = hci_bridge_health();
    CHECK(cmds_written == before, "no HCI_Reset was sent to the controller behind the host's back");
    CHECK(h.resets == 0, "no 'fault recovery' triggered by silence");

    printf("Scenario 4: lane whose completion was lost while the host is awake is freed\n");
    ep_pending = false; ctrl_push_event(20); spin(2); CHECK(ep_pending, "armed");
    ep_pending = false;                           /* completion lost (no callback) */
    sim_now_ms += 1500; ctrl_push_event(21); spin(3);
    CHECK(ep_pending && last_tag == 21, "after the 1 s timeout the next event goes out");

    printf("\n%s (%d failure%s)\n", fails ? "FAILED" : "ALL PASSED", fails, fails == 1 ? "" : "s");
    return fails != 0;
}
