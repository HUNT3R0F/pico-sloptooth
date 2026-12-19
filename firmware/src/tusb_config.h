/**
 * PicoLink (lite) - TinyUSB configuration
 * Release: Bluetooth HCI only.  Debug (-DPICOLINK_DEBUG_CDC): + one CDC log port.
 */
#ifndef _TUSB_CONFIG_H_
#define _TUSB_CONFIG_H_

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CFG_TUSB_MCU
#error CFG_TUSB_MCU must be defined (set by pico-sdk)
#endif

#ifndef CFG_TUSB_OS
#define CFG_TUSB_OS           OPT_OS_PICO
#endif

#ifndef CFG_TUSB_DEBUG
#define CFG_TUSB_DEBUG        0
#endif

#define CFG_TUD_ENABLED       1
#define CFG_TUSB_RHPORT0_MODE (OPT_MODE_DEVICE | OPT_MODE_FULL_SPEED)

#ifndef CFG_TUSB_MEM_SECTION
#define CFG_TUSB_MEM_SECTION
#endif

#ifndef CFG_TUSB_MEM_ALIGN
#define CFG_TUSB_MEM_ALIGN    __attribute__ ((aligned(4)))
#endif

/* ---- Device stack ---- */
#define CFG_TUD_ENDPOINT0_SIZE   64

/* Classes */
#define CFG_TUD_BTH              1
#ifdef PICOLINK_DEBUG_CDC
#define CFG_TUD_CDC              1
#else
#define CFG_TUD_CDC              0
#endif
#define CFG_TUD_MSC              0
#define CFG_TUD_HID              0
#define CFG_TUD_MIDI             0
#define CFG_TUD_VENDOR           0

/* BTH: ISO alternate settings carry SCO (voice) */
#define CFG_TUD_BTH_ISO_ALT_COUNT  2
#define CFG_TUD_BTH_EVENT_EPSIZE   64
#define CFG_TUD_BTH_DATA_EPSIZE    64

/* CDC buffers (debug build only) */
#define CFG_TUD_CDC_RX_BUFSIZE   256
#define CFG_TUD_CDC_TX_BUFSIZE   2048
#define CFG_TUD_CDC_EP_BUFSIZE   64

#ifdef __cplusplus
}
#endif

#endif
