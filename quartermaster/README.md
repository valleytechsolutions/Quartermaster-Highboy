<!--
Copyright (c) 2025 HIGH CODE LLC

TentacleOS is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

TentacleOS is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with TentacleOS. If not, see <https://www.gnu.org/licenses/>.
-->

# Quartermaster Highboy — wardriving development preview

Quartermaster Highboy is a dedicated native application profile for the High Code Highboy P4/C5. The current implementation records passive Wi-Fi/BLE observations, associates fresh UART GPS fixes, evaluates Drive Alerts, saves local sessions, and presents a portrait interface designed for the 240 × 320 display. The Windows simulator runs the same core, classifier, storage writer, artwork, and LVGL screen sources.

This is a **hardware test candidate**. Compilation and simulation do not establish that display orientation, buttons, C5 communication, simultaneous radio operation, audio, GPIO GPS, SD writes, battery behavior, or endurance work on the shipped unit. The board reference is Highboy V2.03 with P4 v3.1–v3.99 support; confirm the actual revision on arrival.

## Run the simulator

The prepared Windows bundle contains `quartermaster_highboy_sim.exe` and `SDL2.dll`. The top-level `Start Quartermaster Simulator.cmd` launches it with demonstration input. No ESP-IDF installation is needed to run the bundle. All displayed networks and locations in the simulator are synthetic. It does not scan the computer's radios.

| Key | Action |
| --- | --- |
| Enter | Skip boot; start drive; open/confirm save; toggle quiet on Alerts/Settings |
| Left / Right | Drive, Devices, Alerts, GPS, Settings, LoRa, RTL-SDR |
| Up on Drive | Pause/resume recording |
| Down on Drive | Toggle quiet |
| Up / Down on Alerts | Browse the eight most recent alerts |
| Escape | Cancel save confirmation or return to Drive |
| Up on Settings, while idle | Cycle GPS baud |
| OK on LoRa / RTL-SDR | Start/stop that receiver independently of the drive |
| Up on LoRa, while stopped | Change receive preset |
| Down on LoRa | Browse packet history |
| Up on RTL-SDR, while stopped | Switch spectrum / ADS-B |
| Down on RTL-SDR, while stopped | Step spectrum tuning through 88-108 MHz |
| G in simulator | Disconnect/reconnect simulated GPS |
| Close window | Save an active simulated session and exit |

The supplied `boot.gif` retains all 46 frames and its 5,700 ms timeline. It is converted to 240 × 128 for the display without cropping. The supplied spyglass is used at boot and in the header. Originals and their SHA-256 hashes are under `assets/`.

## Interface

| Drive overview | Alert detail |
| --- | --- |
| ![Wardrive dashboard](docs/screenshots/drive.png) | ![Alert evidence and Quiet timer](docs/screenshots/alerts.png) |

## Implemented behavior

- **P4:** portrait ST7789/LVGL display, six physical buttons, SDMMC sessions, UART3 receive-only GPS, alert classification and history, quiet toggle, short I2S alert tone, C5 bridge, power readiness checks.
- **C5:** ESP-IDF passive AP sweeps in automatic 2.4/5 GHz band mode, passive BLE advertisements, no Wi-Fi association, bounded observation queue, CRC/version validation, retained batches until acknowledged, host timeout that stops recording and disables the amplifier.
- **GPS:** default 9600 baud; 4800/9600/19200/38400/57600/115200 selectable. GGA and RMC must agree on time and coordinates. Invalid checksums, invalid fixes, poor quality and fixes older than three seconds cannot geotag an observation. A later fix never backfills an older observation. Explicit fix loss creates a history boundary.
- **Drive Alerts:** AP/BLE rules and all 318 vendor prefixes updated against Quartermaster **1.5.9**, commit `e294de051a24bdd1b1630ee45eab9400db7c3398`. Flock, Axon, Meta, watchlist and KARR are enabled by default. Current glasses, camera, tracker, optional adult-device rules and the AirPods pairing-size correction are included. Names remain spoofable evidence. The 1,945 generated reference cases compare categories/confidence with the exact Cardputer Python classifier.
- **Alert policy/audio:** first-hit categories, two-sighting/400 ms gates for other categories, 15-minute absence-based re-alerting for mobile categories, 10-minute Quiet, ignore patterns and secondary-category burst suppression. Current Cardputer caw/siren/ping/blip/oolala waveforms are embedded at its low volume setting. [Alert scope and remaining differences](docs/ALERTS.md).
- **LoRa:** receive-only SX1262 worker, five raw/LoRaWAN/Meshtastic-header presets, history, RSSI/SNR and bounded logging. Optional LoRaWAN header alerts are off by default. The display and SX1262 serialize shared SPI access.
- **RTL-SDR:** native USB receiver adapter targeting generic RTL2832U/R820T2, spectrum at 1.024 MS/s and basic 1090 MHz ADS-B at 2 MS/s. CRC-valid DF17 frames yield ICAO, callsign and Q-bit barometric altitude. [Radio contract and limits](docs/RADIOS.md). Physical compatibility and throughput remain untested.
- **Bounded state:** 2,048 device keys, eight recent observations, eight visible alerts, 16 GPS-history entries, 256 C5 queue records. Saturation caps unique counts and suppresses alerts for additional uncached devices; it is visible in Settings. It does not silently reset the cache.
- **Storage:** checked writes, periodic flush/sync every three seconds, checked close before “Session saved,” partial-file recovery, no formatting of an unrecognized SD card. Recording requires storage, power readiness and the paired C5. A write failure or lost C5 ends the drive through the save path.

AP sweep results do not contain individual reception timestamps. This preview conservatively assigns the sweep start time. Thus AP positions describe the sweep's starting area, with uncertainty that grows during a moving sweep. BLE timestamps are assigned at callback receipt. Bridge clock alignment uses the smallest measured offset per C5 boot. Both timing behavior and radio coexistence need bench/road validation.

## Files on the SD card

Copy `assets/quartermaster.conf.example` to `/quartermaster/quartermaster.conf` to configure baud, category mask and up to eight name/address wildcard watch rules. Simulator-only `FieldBeacon*` is not injected into firmware configuration.

Each drive creates a random eight-hex-digit directory under `/quartermaster/`:

| File | Contents |
| --- | --- |
| `wigle.csv` | WiGLE 1.6-style 14-column rows with valid GPS only; accuracy in meters remains empty because HDOP is not meters |
| `observations.jsonl` | Sampled observations, including unlocated records, radio metadata and BLE advertisement bytes |
| `alerts.jsonl` | Alert category, confidence, evidence text, address and optional coordinates |
| `radios.jsonl` | Full LoRa payload hex/header metadata and sampled decoded ADS-B; fresh receiver GPS when available |
| `summary.json` | Counts, duration, configuration baud, saturation/errors and classifier provenance |

The writer samples repeat observations at 30-second intervals per device, including while GPS is absent. A change between located/unlocated status is recorded immediately; acquiring a fix never delays the first located row. Unlocated observations are retained locally when eligible for the recorder; there is no retroactive geotagging. Device names have control characters and malformed UTF-8 sanitized. These are survey logs, not a raw packet capture. JSON preserves valid UTF-8; the screen font has a more limited glyph repertoire.

Files use `.part` while recording. A normal stop waits for the radio queue to drain, then flushes, closes and renames the files. If the drain exceeds 12 seconds, the screen reports the timeout after saving the data received. On the next firmware startup, recognized incomplete session files are truncated to their last complete newline and renamed `.recovered`; existing recovered files are never overwritten. FAT/SD hardware can still lose data on sudden power loss. Back up sessions before reusing a test card.

## GPS connection for the first bench test

The reference board maps external GPS receive to **P4 GPIO12, UART3 RX**, shown on the V2.03 drawing as J14 pin 13. Verify this against the delivered unit before connecting.

- Breakout 3.3 V power → verified board 3.3 V supply; common GND.
- GPS TX → P4 GPIO12 RX.
- Leave GPS RX and PPS disconnected for this preview. The firmware reads NMEA and does not configure the module. GPIO11 is shared with LF RFID and is not driven as GPS TX.
- Use a GPS breakout with 3.3 V logic. The ATGM336H family is supported through its NMEA UART output; no model-specific commands are required. A clear sky view and antenna are still needed for a fix.

## Firmware pairing and power

These are **dedicated paired Quartermaster firmware images**, not a `.hb` application for stock TentacleOS. The profile has its own `QMH1` protocol, now **version 2** for acknowledged USB mux control. Do not mix this pair with the earlier version-1 preview. Both P4 and C5 images are required. The original TentacleOS protocol headers and firmware projects are unchanged; stock C5 firmware is not compatible with this profile.

The profile reuses the vendor safe-output, charger and Type-C sink drivers. It disables charging and USB power output for the first hardware tests. Charge the device using its confirmed stock firmware first. It rejects recording if battery/power telemetry is unavailable, the reported battery voltage is low, or a relevant fault is present. The charger profile and thermal readings are not certification of the shipped battery. This preview does not yet expose the stock OS's full power menu or automatic ship-mode shutdown.

**Do not use a generic “erase flash” workflow.** On arrival, back up both processors, identify the installed partition table and active app slot, confirm silicon/flash/board revision, and establish the stock recovery path before choosing flash offsets. The bundle includes app binaries, ELF files, bootloader, partition table and build-generated flash metadata for review. The existing reference partition layout is retained: `ota_0` at `0x20000`, `ota_1` at `0x320000`, each 3 MiB. Those offsets are not proof of the delivered unit's layout. No hardware has been flashed during preparation.

## Build from source

Firmware is pinned to **ESP-IDF v6.1** and **LVGL v9.4.0**. The native simulator uses LVGL v9.4.0, SDL2 2.32.10 and a MinGW GCC toolchain. Python 3 with Pillow is needed only to regenerate image assets; generated C assets are included.

```powershell
# In an ESP-IDF v6.1 environment:
idf.py -C quartermaster/p4 build
idf.py -C quartermaster/c5 build

# Existing Windows toolchain helper (paths are configurable):
powershell -ExecutionPolicy Bypass -File quartermaster/tools/build.ps1 -Target sim
powershell -ExecutionPolicy Bypass -File quartermaster/tools/build.ps1 -Target p4
powershell -ExecutionPolicy Bypass -File quartermaster/tools/build.ps1 -Target c5

# Native checks from the build directory:
ctest --output-on-failure
./qm_core_tests.exe
./quartermaster_highboy_sim.exe --headless --radio-exercise --output radio-sessions
./quartermaster_highboy_sim.exe --headless --exercise --output exercise-sessions
./quartermaster_highboy_sim.exe --headless --demo --gps-lost --run-ms 10000 --output no-gps-sessions
```

For another Windows machine, set the IDF/tool paths in `tools/build.ps1` and pass `-Tooling` or set `QM_TOOLING` to the LVGL/SDL2 directory, or invoke CMake on `quartermaster/sim` with `QM_LVGL_DIR`, `QM_SDL_DIR` and matching MinGW compiler paths. The prepared simulator is a 32-bit Windows executable that also runs on 64-bit Windows. `tools/check_exports.py` independently parses completed CSV/JSON logs. `docs/VALIDATION.md` records the actual preparation results.

The dashboard keeps Wi-Fi and BLE readiness separate and shows the remaining Quiet time on every page. Alert details include source, signal, evidence, address, time into the drive and GPS status. Browsing an older alert keeps that alert selected as new entries arrive; single-line names truncate instead of overlapping evidence.

On Linux with SDL2 development headers, use the same simulator target:

```sh
git clone --filter=blob:none --no-checkout https://github.com/lvgl/lvgl.git /tmp/qm-lvgl
git -C /tmp/qm-lvgl checkout --detach c016f72d4c125098287be5e83c0f1abed4706ee5
cmake -S quartermaster/sim -B quartermaster/sim/build -DCMAKE_BUILD_TYPE=Debug -DQM_LVGL_DIR=/tmp/qm-lvgl
cmake --build quartermaster/sim/build --parallel
ctest --test-dir quartermaster/sim/build --output-on-failure
```

The [upstream contribution boundary](docs/UPSTREAM.md) describes the fork/PR structure and stock application integration still required.

## Scope still ahead

Physical reception, GPS, shared-bus timing, audio, power, USB routing and concurrent endurance need the arriving device. The tested AP/BLE classifier is aligned with the pinned 1.5.9 reference, but raw management-frame capture, detailed Remote ID fields, cross-radio/address-handoff folding and Linux incident-correlation policy remain outside this bounded port. [ALERTS.md](docs/ALERTS.md) lists the exact scope.

LoRa mesh chat/transmission, decryption, LoRaWAN authentication/operator attribution, automatic multi-channel scanning, FM/NFM audio playback, aircraft CPR position/velocity, maps, cloud uploads, GPS PPS, persistent on-device settings editing and OTA/application-manager integration remain later work. A category label alone does not establish an acquisition capability.
## Provenance

Hardware support is based on High Code TentacleOS commit `d52521c5c0ee61c44200503ec56a3fd70c8f9728`, under GPL-3.0-or-later. Quartermaster-ESP classifier origins and notices are preserved; the rules are updated in place under `components/Core/qm_classifier/ported/`, with their original license and credits. That classifier includes research from SquachWatch-CYD by skizzophrenic, based on SquachWatch by Talking Sasquach. Quartermaster is maintained by Valleytech Custom Solutions. LVGL uses the MIT license; SDL2 uses the zlib license. The native P4 links AGPL-3.0-only `esp_rtl_sdr`; its combined distribution carries the applicable AGPL terms alongside project GPL notices. Simulator and C5 do not link this component. See `docs/THIRD_PARTY.md` and the bundled licenses.
