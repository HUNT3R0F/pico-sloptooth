# Pico-SlopTooth (PicoLink lite)

Turn a **Raspberry Pi Pico W / Pico 2 W** into a plain **USB Bluetooth + BLE
dongle**. Windows and Linux use their built-in drivers (`BTHUSB` / `btusb`);
nothing to install. Works for Bluetooth devices and for passkeys over the
phone/QR ("hybrid") flow.

This is a slimmed-down, modified fork of
[IONITY PicoLink](https://github.com/Ionity-Global/picolink) (MIT). Compared with the
original it:

* **fixes Windows "Code 43" / adapter disabled after waking from sleep**
* **turns the green LED off while the PC sleeps** (USB bus suspended)
* removes the web portal, Wi-Fi features, OLED/button support, the mounted
  installer drive, nearby-device ("intruder") scanning, GPS, OTA update and
  the desktop console app

What remains is a transparent HCI bridge: Windows' own Bluetooth stack talks to
the Pico's CYW43439 radio. The Pico enumerates as a single Bluetooth device -
no serial port, no drive letter.

## Flash

Hold **BOOTSEL**, plug the Pico in, then copy the right file from
`firmware/prebuilt/` onto the `RPI-RP2` / `RP2350` drive (or run
`scripts/flash.ps1` / `scripts/flash.sh`):

| Board | File |
|---|---|
| Pico 2 W | `picolink-lite-pico2_w.uf2` |
| Pico W | `picolink-lite-pico_w.uf2` |

**First time after upgrading from the original PicoLink on Windows:** open
Device Manager > View > *Show hidden devices*, and uninstall the old "IONITY
Installer Disk", "PicoLink Log Console" (COM port) entries, then unplug and
replug the dongle. They are harmless leftovers, but this gives Windows a clean
slate.

## LED

| Green LED | Meaning |
|---|---|
| solid | radio running, USB active |
| off | PC asleep / USB bus suspended (comes back on resume) |
| slow blink | radio failed to start (not a W board?) |

## If sleep/wake still misbehaves: debug build

`picolink-lite-debug-<board>.uf2` is identical except it also exposes one
serial port streaming a log (`USB suspended`, `USB configured by host`, lane
timeouts, bus errors ...). Open it with any terminal (115200, any settings),
put the PC to sleep and wake it, and look at the sequence. Commands: `STATUS`,
`BOOTLOADER` (reboots into BOOTSEL so you can reflash without the button).

Note: the debug build has two functions (Bluetooth + serial), so Windows treats
it as a slightly different composite device than the release build.

## Build

```bash
export PICO_SDK_PATH=~/pico-sdk   # SDK >= 2.0 with tinyusb + cyw43-driver submodules
cmake -S firmware -B build -GNinja -DPICO_BOARD=pico2_w          # or pico_w
# add -DPICOLINK_DEBUG_CDC=ON for the debug build
ninja -C build                    # -> build/picolink_lite.uf2
```

`firmware/tests/run_tests.sh` runs a host-side simulation of the bridge
(needs only gcc) that replays the sleep/wake sequences described in
[docs/FAQ.md](docs/FAQ.md).

## License

MIT, see `LICENSE`. The IONITY name/brand is reserved by its owner, see `NOTICE`
(brand artwork from the original project has been removed from this fork).
