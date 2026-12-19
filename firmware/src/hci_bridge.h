/** Pico-Sloptooth - CYW43439 HCI <-> USB BTH transparent bridge */
#ifndef HCI_BRIDGE_H
#define HCI_BRIDGE_H

#include <stdbool.h>
#include <stdint.h>

bool hci_bridge_init(void); /* brings up the CYW43 BT core */
void hci_bridge_task(void); /* pump controller->host, call often */
void hci_bridge_watchdog(void); /* bus-error recovery, call from main */
void hci_bridge_usb_reset(void); /* USB host session ended, reset cache */

typedef struct {
    uint32_t rd_errors; /* consecutive HCI Read failures */
    uint32_t wr_errors; /* consecutive HCI Write failures */
    uint32_t resets; /* HCI resets issued because of bus errors */
    bool faulted;
} hci_health_t;

hci_health_t hci_bridge_health(void);

#endif
