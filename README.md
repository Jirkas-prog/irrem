# IRrem

[English](README.md) · [Česky](README.cs.md)

An ESP32 infrared remote bridge with a local web interface, virtual buttons and MQTT integration for Home Assistant and Node-RED. Hardware: the original TTGO T-Display.

[![Virtual remote with eight example buttons for switching, dimming and selecting scenes](docs/previews/irrem.webp)](docs/previews/irrem.webp)

_Web interface with sample buttons. Assign an infrared signal and an action to each control._

[Browse the full project catalog](https://github.com/Jirkas-prog/Jirkas-prog/blob/main/catalog.md)

## English and Czech

The web interface supports **EN/CZ**. Select a language in the top bar; the choice is saved in the browser and restored on the next visit. A first visit uses Czech for a Czech browser and English otherwise. Switching also works when browser storage is unavailable.

Button names, command names, entered settings and passwords remain unchanged when switching languages. The language choice is local to the browser. Menus, status messages, diagnostics, configuration errors and firmware-update messages use the selected language.

Select **System → Display language** to set the LCD to Czech (`cs`) or English (`en`), then save. This separate choice is stored on the device, survives restart and is included in full system backups. An upgrade from 0.3.2 keeps Czech on the LCD. Czech accents are rendered above the small built-in font; other unsupported characters use one `?` per character on the LCD only. Long rows are clipped at a character boundary. Stored names and protocol values are never translated.

## Hardware and wiring

Use the **original ESP32 TTGO T-Display**, 4 MB flash, ST7789 135 × 240 display; this configuration is not for the T-Display S3. Connect the receiver's signal to GPIO25, ground to GPIO26 and supply to GPIO27, matching the firmware's existing low-current receiver wiring. Check the receiver's pin order and 3.3 V compatibility before connecting it. GPIO26 is driven low and GPIO27 high; do not use these pins as a general power supply. The onboard GPIO35 button toggles the display. GPIO0 held for three seconds while disconnected starts the fallback access point.

## Build and configuration

Build firmware **0.3.3** with [PlatformIO](https://docs.platformio.org/en/latest/platforms/espressif32.html). Dependencies and the board configuration are pinned in `platformio.ini`:

```sh
pio run -e tdisplay
```

For a first USB installation, select the board's serial port and run `pio run -e tdisplay -t upload --upload-port PORT`, replacing `PORT` with that port. This writes firmware and the supplied partition table. Keep `partitions.csv`: configuration occupies a separate 128 KiB NVS partition and each OTA slot has 1,966,080 bytes. There are no prebuilt binaries or automatic Store firmware updates; the Store card opens this build guide.

Configure Wi-Fi and MQTT at runtime in the web interface. With no Wi-Fi configured, or after 30 seconds disconnected, the device opens `IRrem-…`. Join that **open access point** and open `http://192.168.4.1`. After connection, use the IP shown on the LCD or `http://irrem.local`; a bare `http://irrem` additionally depends on your network's DNS. The access point turns off when the station connects. Use a trusted local network: the configuration web server has no login or HTTPS.

For example, set broker host to `mqtt.example.org`, port `1883` and base topic `wifi2mqtt`. Replace the example host and credentials with your own reachable broker. Enter a hostname without `mqtt://` or a port; Home Assistant add-on internal names may not resolve from the ESP32. TLS requires the broker's CA certificate. Keep credentials and full system backups private.

## Update and recovery

1. Before updating, export both **Buttons → Backup** and **System → Full backup**. Full backups contain Wi-Fi and MQTT credentials.
2. Build the new source. On an existing compatible partition layout, select `.pio/build/tdisplay/firmware.bin` in **System → Firmware update · OTA**, or upload over USB. Keep power connected. No hardware upload is part of the automated tests.
3. Version 0.3.3 accepts 0.3.2 settings and full `IRREM03` backups, preserving buttons, actions, network settings and display timeout. It writes version 4 settings and `IRREM04` full backups. Button-only backups remain `IRREM03`. Inspect the restore preview before confirming.
4. If Wi-Fi fails, wait for the fallback access point and correct the settings. GPIO35 wakes a blank display. If firmware does not start, use USB; if necessary hold GPIO0 while resetting to enter the ESP32 download mode, then release it.
5. To return to 0.3.2, keep a **pre-upgrade full backup**: that firmware cannot read version 4 system settings. In USB download mode, `python -m esptool --chip esp32 --port PORT erase_region 0x10000 0x20000` clears IRrem configuration only. Upload the old source build and restore its old full backup. This reset loses settings not backed up. To completely remove IRrem, `pio run -e tdisplay -t erase --upload-port PORT` erases the entire flash; another firmware must then be installed.

USB recovery, OTA and electrical behavior require verification on the actual board. See [validation results and limits](VALIDATION.md) and [changes](CHANGELOG.md).

## Tests

After the PlatformIO build downloads its libraries, on Windows with Visual Studio 2022 C++ tools run `tools/test-core.cmd` for the five host test suites. The browser checks use a local simulated device and require no ESP32 connection:

```sh
npm ci
npx playwright install chromium
npm run test:web
```

For manual interface testing, `node tests/web.cjs` starts the same local fixture. See [VALIDATION.md](VALIDATION.md) for completed checks and their limits.

## Repository contents

Source code, build configuration and tests. Keep credentials, installation records, device backups and compiled firmware outside Git. Fill in your own settings locally. Dependencies and attribution are listed in [THIRD_PARTY.md](THIRD_PARTY.md).

## Terms

This repository currently has no project-wide license file. Public availability alone does not grant a license to reuse or redistribute its original code; see [GitHub's licensing guidance](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/licensing-a-repository). Third-party components retain their own licenses. Use the firmware only with compatible hardware and verify operation before relying on it for lighting control.

[Jirkas-prog project directory](https://github.com/Jirkas-prog) · [Home Assistant add-ons](https://github.com/Jirkas-prog/home-assistant-addons)
