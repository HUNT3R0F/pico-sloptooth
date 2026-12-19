#pragma once
#include <stdint.h>
#include <stddef.h>
#define CYW43_THREAD_ENTER
#define CYW43_THREAD_EXIT
int cyw43_bluetooth_hci_init(void);
int cyw43_bluetooth_hci_read(uint8_t *buf, uint32_t max, uint32_t *len);
int cyw43_bluetooth_hci_write(uint8_t *buf, size_t len);
void cyw43_bluetooth_hci_process(void);
