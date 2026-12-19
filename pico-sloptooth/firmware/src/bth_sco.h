/**
 * IONITY PicoLink — SCO (voice) extensions to the TinyUSB BTH class
 *
 * Upstream TinyUSB parses the isochronous endpoints but never opens them
 * ("ep_voice[2]; // Not used yet", and a literal TODO in the SET_INTERFACE
 * handler), so headset/hands-free audio cannot cross the bridge. This project
 * vendors a patched bth_device_sco.c that implements the alternate-setting
 * switch plus both SCO directions; these are the extra entry points.
 */
#ifndef BTH_SCO_H
#define BTH_SCO_H

#include <stdint.h>
#include <stdbool.h>

/* Largest SCO packet we accept from the host, per isochronous interval.
 * HCI SCO is 3 bytes of header + payload; 64 covers CVSD and mSBC. */
#ifndef CFG_TUD_BTH_ISO_EPSIZE
#define CFG_TUD_BTH_ISO_EPSIZE 64
#endif

/* controller -> host voice */
bool     tud_bt_sco_data_send(void *data, uint16_t len);
/* 0 when no SCO channel is active */
uint8_t  tud_bt_sco_alt(void);
uint16_t tud_bt_sco_packet_size(void);

/* host -> controller voice; implemented by the bridge */
TU_ATTR_WEAK void tud_bt_sco_data_received_cb(void *data, uint16_t len);
TU_ATTR_WEAK void tud_bt_sco_data_sent_cb(uint16_t sent_bytes);
TU_ATTR_WEAK void tud_bt_sco_alt_changed_cb(uint8_t alt);

/* USB bus was reset: every in-flight transfer has been dropped without a
 * completion callback. Implemented by the bridge. */
TU_ATTR_WEAK void tud_bt_reset_cb(void);

#endif
