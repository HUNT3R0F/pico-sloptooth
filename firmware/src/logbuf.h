/* Pico-Sloptooth - debug logging */

#ifndef LOGBUF_H
#define LOGBUF_H

#ifdef PICOLINK_DEBUG_CDC
void log_init(void);
void logf_pl(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void log_pump_cdc(void); /* call from main loop */
void log_handle_cdc_input(void); /* tiny command parser: STATUS / BOOTLOADER */
#else
#define log_init()              ((void)0)
#define logf_pl(...)            ((void)0)
#define log_pump_cdc()          ((void)0)
#define log_handle_cdc_input()  ((void)0)
#endif

#endif
