# PicoLink lite - FAQ

**Where do I download the driver?**
Nowhere. The dongle enumerates as a standard USB Bluetooth radio (class
`E0/01/01`), so Windows 10/11 binds its inbox `BTHUSB` driver and Linux binds
`btusb`.

**What was the "Code 43 after sleep" problem?**
Two bugs in the original firmware, both visible when the PC sleeps:

1. TinyUSB silently discards in-flight USB transfers on a bus reset (which
   Windows can issue when it wakes the port) and never calls a completion
   callback for them. The bridge kept its "endpoint busy" flag forever, so no
   Bluetooth event ever reached Windows again; Windows timed out talking to the
   radio and disabled it with Code 43. The class driver's reset handler was
   empty. Now it clears its state and tells the bridge, which also discards
   stale controller data and frees any lane stuck for >1 s while the host is awake.
2. A "stall watchdog" treated 15 s of controller silence as a fault and sent an
   `HCI_Reset` to the radio. An idle radio (PC asleep) is silent, so the
   controller was being reset behind Windows' back every ~15 s, leaving the
   driver out of sync. That detector is removed; only real SPI bus errors
   trigger recovery, and never while the bus is suspended.

These are fixed by code analysis and a host-side simulation
(`firmware/tests/`); please confirm on your hardware. If it still fails, flash
the debug build and look at the log around sleep/wake.

**Why is the LED off while the PC sleeps?**
It follows the USB suspend state. If your PC cuts USB power in sleep the Pico
is off anyway; if it keeps the port powered, the firmware turns the LED off on
suspend and back on at resume. The LED may also go dark if Windows
selectively suspends an idle dongle.

**Does the Pico wake the PC (e.g. a Bluetooth mouse)?**
No. Remote wakeup is not advertised.

**Wi-Fi?**
No Wi-Fi features. The CYW43439's firmware blob (which includes the Wi-Fi
core) is still loaded because the chip needs it to boot its Bluetooth core;
nothing uses it.

**Does call audio (HFP) work?**
SCO voice is bridged over the USB isochronous endpoints (unchanged from the original).

**Which OSes are supported?**
Windows 10/11 and Linux with BlueZ. macOS is not supported for external HCI dongles.
