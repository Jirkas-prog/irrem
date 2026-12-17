# Validation

## Independent LCD language — December 17, 2026

- Baseline: public main at `96f30cfd08ab3cafd9221087e393b2c0fca3ac53`, firmware 0.3.2. The repository had no tags, GitHub releases or distributed firmware binaries. Version 0.3.3 keeps that source-only publication model.
- `pio run -e tdisplay`: original ESP32 TTGO T-Display build passed with the pinned dependencies. Static RAM: 121,472 / 327,680 bytes (37.1%); flash is about 1.22 MB of the 1,966,080-byte OTA slot (61.8%). Runtime heap and stack headroom on hardware were not measured. The existing TFT_eSPI warning about absent touch hardware is expected for this board.
- Five Windows / MSVC host suites passed. Display checks exercise 128 state combinations in each language, all 30 Czech accented letters, character-boundary clipping, row bounds, unchanged-row suppression and buffer allocation failure.
- Storage simulation covers a clean store, the unchanged 0.3.2 version 3 layout, preservation of catalog/network settings and custom Czech names, `cs → en → serialized restart → cs`, partial settings updates and rejected language values. It checks old/new full backup headers, unchanged button backup headers and invalid size/version rejection. No real NVS partition was accessed.
- Eight Chromium tests passed against a local simulated device: independent LCD/web choices, a clean profile and an upgraded profile, saved choice after simulated device/browser reload, untouched draft settings and user names, browser locale detection, unavailable browser storage, translated errors, 340/360 px controls and offline status. They do not emulate the ESP32 HTTP server or physical flash.
- Store manifest validation passed using `tools/Store.Index check`. The card remains a build-guide link, with equivalent Czech/English metadata. Existing screenshots use sample data; their files contain no EXIF, XMP or textual metadata. No images or firmware binaries were repackaged.

No ESP32 was flashed, no OTA request was sent and no live MQTT/Home Assistant system was used. Physical LCD appearance, receiver behavior, electrical wiring, USB recovery, OTA and runtime memory remain hardware checks. The bilingual README documents recovery and the pre-upgrade backup required for a downgrade to 0.3.2. There is no binary signature to verify in this source-only update, and the repository has no configured CI workflow.

## English/Czech web interface — November 2, 2026

- Firmware 0.3.2: `pio run -e tdisplay` passed, including the embedded translation asset and HTTP route.
- `tools/test-core.cmd`: all five host suites passed (IR engine, configuration, gestures, display and Wi-Fi fallback).
- `npm run test:web`: six Chromium tests passed against the local simulated device. They cover switching both ways, preserving draft settings and user names, avoiding configuration writes, restoring the language after reload, Czech browser preference, unavailable storage, backend errors, mobile access and correct offline status after switching.
- Node.js syntax checks for the web scripts passed.

No physical device was flashed or tested during this change. A successful build and simulated browser tests do not establish hardware or live MQTT behavior. Compiled binaries are not included in this source update.

## Initial source import — November 1, 2026

All five Windows / MSVC 2022 host suites passed. Gitleaks 8.30.1 found no secrets in the exported source; examples used placeholders. A complete firmware build, board installation and tests connected to real hardware were not performed during that initial import.
