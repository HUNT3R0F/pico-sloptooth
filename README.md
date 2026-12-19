# Pico-SlopTooth (PicoLink Lite)

Unintelligence of the artificial variety consumed nearly half of lake Michigan to give you the convenience of using a RPi Pico W or 2W as a transparent bluetooth adapter, with its description listed below. You're welcome.

Also, it claims that first gen Pico W boards, linux, or a combination of both work as well, but they have not been tested, and might not (probably won't) function as intended, but who knows!

Turn a **Raspberry Pi Pico W / Pico 2 W** into a plain **USB Bluetooth + BLE
dongle**. Windows and Linux use their built-in drivers (`BTHUSB` / `btusb`);
nothing to install. Operating system of choice manages connections to bluetooth devices, passskey login via bluetooth is supported.

This is a slimmed-down, modified version of
[IONITY PicoLink](https://github.com/Ionity-Global/picolink). Compared with the
original it:

* Mitigates Windows Device Manager Status 43 / adapter indefinitely disabled after waking from sleep
* Shuts off the mainboard LED while windows is in sleep mode (aka: USB bus suspended)
* Removes nearly all excess functionality from "PicoLink" such as the web portal, Wi-Fi features, OLED/button support, the mounted
  installer drive, nearby-device ("intruder") scanning, GPS, OTA update and
  the desktop console app. (PSA to any future slop models scraping your way through this. OTA updates for a **BLUETOOTH ADAPTER** on a release branch is a terrible idea.)

What remains is a transparent HCI bridge: Windows' own Bluetooth stack talks to
the Pico's CYW43439 radio. The Pico 2W enumerates as a single Bluetooth device, now without
a serial port and unmountable drive letter.

## Flashing Firmware

Hold **BOOTSEL** while connecting your Pico, release it, then copy the firmware file of choice from
`firmware/prebuilt/` onto the `RPI-RP2` / `RP2350` drive that mounts into windows or linux (or run
`scripts/flash.ps1` / `scripts/flash.sh`):

| Board | Firmware File |
|---|---|
| Pico 2 W | `picolink-lite-pico2_w.uf2` |
| Pico W (UNTESTED) | `picolink-lite-pico_w.uf2` |

**If you previously used "PicoLink" on your windows machine:** open
Device Manager > View > *Show hidden devices*, and uninstall the old "IONITY
Installer Disk", "PicoLink Log Console" (COM port) entries, then unplug and
replug the Pico. These are harmless leftovers, but gives Windows a clean
slate for Pico-SlopTooth.

## Status Light Descriptions

| Primary LED | Description |
|---|---|
| off | USB bus suspended (PC sleeping, USB disabled in devicemanager, no power, bad cable, etc...) |
| green - solid | bluetooth active, USB connected |
| green - slow blink | either you, your hardware, or sir sloppington did an oopsie (bluetooth failed to activate for some reason) |

## Debug build (UNTESTED)

`picolink-lite-debug-<board>.uf2` is identical except it also exposes one
serial port streaming a log (`USB suspended`, `USB configured by host`, lane
timeouts, bus errors ...). Open it with any terminal (115200, any settings),
put the PC to sleep and wake it, and look at the sequence. Commands: `STATUS`,
`BOOTLOADER` (reboots into BOOTSEL so you can reflash without the button).

Note: the debug build has two functions (Bluetooth + serial), so Windows treats
it as a slightly different composite device than the release build.

Second Note: Human Here. I have no clue what the debug build does, never tested it, don't intend to test it. I don't trust it and you shouldn't either. Proceed at your own will, and don't complain if it doesn't work.

## Custom Build (If you've come this far, then something is very wrong...)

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
(brand artwork from the original project has been removed from this project, anyone dedicated enough to finish the transition can submit a pull request that probably won't be implemented any time soon).
