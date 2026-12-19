/** PicoLink (lite) - CYW43439 HCI <-> USB BTH transparent bridge */
#ifndef HCI_BRIDGE_H
#define HCI_BRIDGE_H

#include <stdbool.h>
#include <stdint.h>

bool hci_bridge_init(void);        /* brings up the CYW43 BT core           */
void hci_bridge_task(void);        /* pump controller->host, call often     */
void hci_bridge_watchdog(void);    /* bus-error recovery, call from main    */

/* The USB host session ended or restarted (bus reset, re-enumeration,
 * unplug). Any transfer that was in flight is gone and its completion
 * callback will never fire, so forget it and discard stale controller data. */
void hci_bridge_usb_reset(void);

typedef struct {
    uint32_t rd_errors;      /* consecutive cyw43_bluetooth_hci_read failures */
    uint32_t wr_errors;      /* consecutive write failures                    */
    uint32_t resets;         /* HCI resets issued because of bus errors       */
    bool     faulted;
} hci_health_t;

hci_health_t hci_bridge_health(void);

#endif
