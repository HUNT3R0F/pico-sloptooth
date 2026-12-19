/**
 * PicoLink (lite) - common definitions
 * Original project: IONITY PicoLink, (c) 2026 Ionity Global (Pty) Ltd, MIT licensed (code).
 */
#ifndef PICOLINK_H
#define PICOLINK_H

#include <stdint.h>
#include <stdbool.h>

#define PICOLINK_VERSION      "1.6.0"
#define PICOLINK_PRODUCT      "IONITY PicoLink"

typedef enum {
    RADIO_OFF = 0,      /* controller failed to start (LED blinks) */
    RADIO_ON  = 1,
} radio_state_t;

typedef struct {
    volatile radio_state_t radio;
    volatile bool     usb_mounted;
    volatile bool     usb_suspended;   /* host put the bus into suspend (PC asleep / idle) */
    volatile uint32_t tx_pkts;         /* controller -> host */
    volatile uint32_t rx_pkts;         /* host -> controller */
    volatile uint32_t tx_bytes;
    volatile uint32_t rx_bytes;
    volatile uint32_t drops;
} picolink_state_t;

extern picolink_state_t g_pl;

#endif
