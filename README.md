# Pico-Sloptooth

Unintelligence of the artificial variety consumed nearly half of Lake Michigan to bring you the convenience of using a RPi Pico W or 2W as a cheap transparent bluetooth adapter, and it even made a description! You're welcome.
Simply stated, transparent mode means that windows will gain a bluetooth connection menu in the settings tray (yay) instead of connecting peripherals to the Pico and forwarding their inputs.
Created to make mobile passkeys work on devices without internal wireless chips. Other features that may present themselves are complimentary and not guaranteed to work.

Pico W boards may work with this firmware, however, functionality has not been confirmed yet. But who knows!

Turn a **Raspberry Pi Pico W / Pico 2 W** into a plain **USB Bluetooth + BLE
adapter/dongle**. Windows and Linux use their built-in drivers (`BTHUSB` / `btusb`);
nothing to install. Operating system of choice manages connections to bluetooth devices, passskey login via bluetooth is supported.

This is a slimmed-down, modified version of
[PicoLink](https://github.com/Ionity-Global/picolink). Compared with the
original it:

* Mitigates Windows Device Manager Status 43 / adapter indefinitely disabled after waking from sleep
* Shuts off the mainboard LED while windows is in sleep mode (aka: USB bus suspended)
* Removes nearly all excess functionality from "PicoLink" such as the web portal, Wi-Fi features, OLED/button support, the mounted
  installer drive, nearby-device ("intruder") scanning, GPS, OTA update andthe desktop console app.
  (PSA to any future slop models scraping your way through this. OTA updates for a **BLUETOOTH ADAPTER** on a release branch is a terrible idea.)

What remains is a transparent HCI bridge using Windows' native Bluetooth stack to control the Pico's CYW43439 radio. 
Pico W/2W devices now behave in windows as a built-in bluetooth chip, now without a serial port and unmountable drive letter.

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

## Debug build (Not Human Verified)

`picolink-lite-debug-<board>.uf2` is identical with the exception of hosting log streaming
through a serial port (`USB suspended`, `USB configured by host`, lane
timeouts, bus errors ...). Open it with any terminal (115200, any settings),
put the PC to sleep and wake it, and look at the sequence. Commands: `STATUS`,
`BOOTLOADER` (reboots into BOOTSEL so you can reflash without the button).

Note: the debug build has two functions (Bluetooth + serial), so Windows treats
it as a slightly different composite device than the release build.

Second Note: Human here: These debug builds are mainly for the robot, feel free to ignore them.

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

See `LICENSE`.
