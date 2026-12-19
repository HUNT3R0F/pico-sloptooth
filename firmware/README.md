# PicoLink lite firmware

RP2040/RP2350 firmware: transparent CYW43439-HCI <-> USB-BTH bridge.

| File | Role |
|---|---|
| `src/main.c` | start-up, USB state callbacks, status LED |
| `src/hci_bridge.c` | the bridge: HCI packets controller <-> USB, session reset handling, bus-error recovery |
| `src/bth_device_sco.c` | TinyUSB Bluetooth class driver, patched for SCO voice and for bus-reset handling |
| `src/usb_descriptors.c` | USB descriptors (Bluetooth only; + CDC log port in the debug build) |
| `src/logbuf.c` | debug build only: ring log + serial console |
| `tests/` | host-side simulation of the bridge (`run_tests.sh`) |

Build instructions are in the top-level README.
