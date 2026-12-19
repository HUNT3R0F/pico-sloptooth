/* host-side stand-ins for the bits of TinyUSB the bridge uses */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#define TU_ATTR_WEAK __attribute__((weak))
bool tud_mounted(void);
void tud_task(void);
bool tud_bt_event_send(void *e, uint16_t n);
bool tud_bt_acl_data_send(void *e, uint16_t n);
bool tud_bt_sco_data_send(void *e, uint16_t n);
uint8_t tud_bt_sco_alt(void);
