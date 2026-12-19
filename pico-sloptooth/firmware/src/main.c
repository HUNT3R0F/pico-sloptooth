/**
 * PicoLink (lite) - USB Bluetooth/BLE dongle firmware for Raspberry Pi Pico W / Pico 2 W
 *
 * Derived from IONITY PicoLink, (c) 2026 Ionity Global (Pty) Ltd, MIT licensed.
 *
 * The Pico is a transparent HCI bridge: the PC's own Bluetooth stack talks to
 * the on-board CYW43439 radio through a standard USB Bluetooth class device.
 *
 * LED (green, on the radio chip): solid = radio up and USB bus active,
 *                                 off   = PC asleep / USB bus suspended,
 *                                 blink = radio failed to start.
 */
#include <string.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "tusb.h"

#include "picolink.h"
#include "hci_bridge.h"
#include "logbuf.h"

picolink_state_t g_pl;

/* ---- USB device state callbacks ------------------------------------------ */

void tud_mount_cb(void) {
    g_pl.usb_mounted = true;
    hci_bridge_usb_reset();          /* also clears usb_suspended */
    logf_pl("USB configured by host");
}

void tud_umount_cb(void) {
    g_pl.usb_mounted = false;
    hci_bridge_usb_reset();
    logf_pl("USB disconnected");
}

void tud_suspend_cb(bool remote_wakeup_en) {
    (void)remote_wakeup_en;
    g_pl.usb_suspended = true;
    logf_pl("USB suspended (host asleep/idle)");
}

void tud_resume_cb(void) {
    g_pl.usb_suspended = false;
    logf_pl("USB resumed");
}

/* ---- status LED ---------------------------------------------------------- */

static bool cyw43_ok;

static void led_set(bool on) {
    static int last = -1;
    if (last == (int)on) return;
    last = on;
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, on);
}

static void led_task(void) {
    if (!cyw43_ok) return;

    /* PC asleep / bus suspended: LED off */
    if (g_pl.usb_suspended) { led_set(false); return; }

    if (g_pl.radio == RADIO_ON) { led_set(true); return; }

    /* radio failed to start: slow blink */
    static absolute_time_t next;
    static bool on;
    if (time_reached(next)) {
        next = make_timeout_time_ms(500);
        on = !on;
        led_set(on);
    }
}

/* ---- main ---------------------------------------------------------------- */

int main(void) {
    memset(&g_pl, 0, sizeof(g_pl));
    g_pl.radio = RADIO_ON;

    log_init();
    logf_pl("PicoLink lite v%s", PICOLINK_VERSION);

    bool bt_ok = false;
    if (cyw43_arch_init() != 0) {
        logf_pl("FATAL: cyw43 init failed");
    } else {
        cyw43_ok = true;
        led_set(true);
        bt_ok = hci_bridge_init();
    }
    if (!bt_ok) {
        g_pl.radio = RADIO_OFF;
        logf_pl("Radio unavailable - is this a W board?");
    }

    tusb_init();
    logf_pl("Ready. Waiting for host...");

    while (true) {
        /* poll-mode cyw43_arch: the driver only runs when we pump it */
        if (cyw43_ok) cyw43_arch_poll();
        tud_task();
        hci_bridge_task();
        hci_bridge_watchdog();
        log_pump_cdc();
        log_handle_cdc_input();
        led_task();
    }
}
