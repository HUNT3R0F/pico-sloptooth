# Pico-Slopooth - FAQ

**Do I need a custom driver for bluetooth functionality?** 

No. Your Pico will act as a standard USB Bluetooth radio (class
`E0/01/01`). Windows binds its inbox `BTHUSB` driver and Linux binds
`btusb`.

 
**Why Rebuild PicoLink?**

Firstly, PicoLink implements numerous features and minor annoyances that are removed from Pico-Sloptooth for your convenience and mine.

Secondly, two major bugs exist in the original firmware, both relating to how windows handles USB in sleep mode:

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
(`firmware/tests/`).

Note: Connecting audio devices MAY create temporary issues with future connections on windows devices. Reconnecting USB usually fixes this immediately.
 
**Why does the mainboard LED disable even while power is connected?**

It follows the USB suspend state. This firmware turns the LED off during
suspend and back on at resume. The LED may also go dark if Windows
selectively suspends an idle dongle or if power to the Pico is removed entirely.

 
**Can the Pico wake the PC (e.g. moving a connected Bluetooth mouse)?**

No. USB power-on is not a feature of this firmware.


**Can I also use my Pico as a wifi adapter?**

Pico-Sloptooth does not currently support 2.4 GHz network tethering.


**Does call audio (HFP) work?**

Hopefully: SCO voice is bridged over the USB isochronous endpoints.
Bluetooth audio devices are not guaranteed to function.


**Which OSes are supported?**

Windows 10/11 and (supposedly) Linux with BlueZ. macOS is not supported for external HCI dongles.
