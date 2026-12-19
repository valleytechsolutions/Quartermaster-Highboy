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

# Quartermaster — stock Highboy app

Quartermaster is a built-in app in the stock **Apps → Quartermaster** carousel.
It records passive Wi-Fi/BLE observations, associates UART GPS fixes, evaluates
Drive Alerts and saves sessions to microSD. It builds into the normal TentacleOS
P4 application and uses the stock C5 SPI v2 contract. The underlying branch is
official `HighCodeh/TentacleOS:dev` at `f2848e37b1502b3c82f28ba5e9e6530bc37bea61`.
This is a development candidate: no shipped Highboy has been tested or flashed.

## Open and control

The spyglass card opens the five-page app: Drive, Devices, Alerts, GPS and
Settings. The original 46-frame boot animation plays on every opening, with its
5,700 ms timeline retained. It uses the supplied artwork and a 240 × 128
conversion without cropping. The UI follows the selected stock theme; artwork
keeps its gold colors. Quartermaster temporarily selects portrait orientation
and restores the prior orientation on exit, including entry from landscape.

| Control | Behavior |
| --- | --- |
| Left / Right | Change page |
| OK on Drive | Start, or open the save confirmation |
| Up on Drive | Pause/resume observations |
| Down on Drive | Toggle ten-minute Quiet |
| Up / Down on Alerts | Browse the eight most recent alerts |
| OK on Alerts / Settings | Toggle Quiet |
| Up on Settings, idle | Cycle GPS baud |
| Back while booting | Skip animation |
| Back on Drive while recording | Confirm save and return to Apps after cleanup |
| Back on Drive while idle | Return to the stock Apps carousel |
| Back on other pages | Return to Drive |

Save and exit waits for capture shutdown, pending records and checked file
completion. Forced screen teardown requests the same asynchronous cleanup;
resources stay reserved until the worker confirms release. Failure to stop BLE
keeps cleanup pending and retries, rather than freeing resources still in use.
An unsuccessful save remains visible for review before the user leaves. GPS
status switches off after capture stops; historical alert coordinates stay saved.
Opening a view of a Companion-owned drive does not transfer its ownership.

## Recording and alerts

The P4 service uses the existing `wardrive` worker for GPS/header ownership,
passive dual-band Wi-Fi scans, scan midpoint timestamps and historical fixes.
It receives copied records through a bounded queue; it does not replace the
stock radio bridge or take over radios held by another app. BLE advertisements
use a stock `spi_session` and are validated, copied and converted from NimBLE
address order before classification. BLE busy/unavailable remains visible while
Wi-Fi recording can continue. No association, transmission or packet injection
is added by Quartermaster.

The shared classifier retains the Quartermaster 1.5.9 AP/BLE reference,
`e294de051a24bdd1b1630ee45eab9400db7c3398`, including vendor-prefix rules,
watch/ignore patterns, repeat-sighting policy, suppression and evidence text.
See [alert policy](../../quartermaster/docs/ALERTS.md). Alerts describe received
evidence; advertised names and addresses do not authenticate a device or owner.
The stock app uses the stock audio service for a short notification chime.
Category-specific PCM from the legacy preview is not used by this integration.

Bulk session data, event queues and worker stack use checked PSRAM allocation.
SD ownership spans the drive and save so USB mass-storage or remount cannot
invalidate an active writer. Queue loss, storage errors and unavailable radios
are exposed in the UI. A full cache is reported; unique counts are bounded.
Quiet and pause do not stop navigation or GPS status updates.

## GPS and storage

The board reference receives NMEA on **P4 GPIO12 / UART3 RX** (V2.03 J14 pin 13).
Verify the delivered board's pin map first. Connect 3.3 V-compatible GPS TX to
RX, common ground and the verified 3.3 V supply. ATGM336H-compatible GGA/RMC
output is supported. GPS RX and PPS are unused; no module configuration is sent.
Bauds: 4800, 9600 (default), 19200, 38400, 57600 and 115200.

GGA/RMC validation, checksum/quality checks and freshness gates prevent stale or
invalid fixes from becoming coordinates. Wi-Fi records use the stock scan
midpoint approximation and its nearest valid fix; moving accuracy still needs
measurement. BLE uses local receive-time GPS history. A later fix never
backfills older records. GPS disconnect and UART overflow invalidate history.

Sessions live at `/sdcard/quartermaster/session-*`. Located observations go to
`wigle.csv`; unlocated observations stay in `observations.jsonl`; alert evidence
goes to `alerts.jsonl`; `summary.json` records counts and errors. Repeat samples
are bounded per device. Active files use `.part`; successful stop flushes,
closes and renames them. On the next start, incomplete files can be retained as
`.recovered` without overwriting an earlier recovery. Power-loss durability
still depends on the card and filesystem.

Copy [quartermaster.conf.example](../../quartermaster/assets/quartermaster.conf.example)
to `/quartermaster/quartermaster.conf` on the card for watch/ignore patterns,
category mask, repeat timing and initial GPS baud. Files can be inspected with
the stock storage tools after the session has stopped.

## Companion

**Apps → Quartermaster** in the embedded Companion provides start/save-stop,
pause, Quiet, baud, live status and alert history through the same service.
The shared adapter works with the existing Web, BLE and USB Host Link transport
interfaces. See the [protocol contract](../host_link/quartermaster-commands.md).

Radio ownership applies to the control transport too: Wi-Fi WebUI can prevent
the Wi-Fi survey from starting, and BLE Companion can leave BLE survey busy.
USB is the intended full-survey control transport. Errors remain explicit.
Closing a Companion-owned drive waits for save; disconnect or a 30-second
request-lease expiry requests cleanup. Closing a read-only view of a drive
started on the device leaves that drive running.

The firmware handlers and embedded browser adapter are implemented and tested
with host fixtures. Real BLE/USB/Web device sessions have not been exercised.
Separate external Companion application source was not available in this
checkout; its dedicated Quartermaster screen remains an integration item.

## Build, assets and simulator

Use ESP-IDF **v6.1** and the regular `firmware_p4/build` and
`firmware_c5/build` directories. `./tools/build.sh` builds the pair. Windows
users can use `quartermaster/tools/build.ps1 -Target p4` and `-Target c5` with
`-IdfPath` pointing to v6.1. The helper forces Ninja response files for Windows
command-length limits. Check out pinned SDK/dependency sources with LF line
endings (`git -c core.autocrlf=false clone ...`); exact source checks reject
CRLF-transformed inputs. Do not weaken the hash checks or edit managed sources.

The stock boot animation lives in `firmware_p4/assets/quartermaster/boot.gif`.
**It requires the matching P4 assets image**. An app-only update does not install
it. The spyglass is embedded in the application; a missing GIF shows an explicit
assets-install message. Use the existing guarded
[Highboy deployment procedure](../highboy/APP_UPDATE.md) after identifying and
backing up the delivered hardware. These builds preserve stock power/charging
services. They do not use the old preview's charge-disabled power policy.

The [simulator guide](../../quartermaster/README.md) builds the same portable
recorder, classifier and renderer. `--stock` selects the five-page stock app
presentation. Native launcher/resource behavior is separately exercised with
the real lifecycle wrapper and service under hardware mocks; the simulator is
not a complete TentacleOS emulator.

## Scope and acceptance

LoRa and RTL-SDR remain available through their existing stock TentacleOS apps.
Quartermaster-specific LoRa/RTL-SDR pages, shared-session logging and receiver
controls are **not connected to the new native app**. The previous experimental
radio sources/simulator remain under `quartermaster/`; they are not proof of
stock-app radio integration or generic RTL2832U/R820T2 hardware compatibility.

No `.hb` loader or ABI change is required. The current `.hb` API does not provide
the GPS and writable session-storage interfaces this app needs. This native
contribution is intended for review against official `dev`; it is not a signed
SD-card app or an upstream-approved release.

See [validation](../../quartermaster/docs/VALIDATION.md),
[upstream preparation](../../quartermaster/docs/UPSTREAM.md) and
[source notices](../../quartermaster/docs/THIRD_PARTY.md). Physical acceptance
must cover both orientations, selected themes, keys, audio, actual GPIO/GPS,
C5 coexistence, SD failure/recovery, repeated launcher entry/exit, USB/BLE
Companion cleanup, power behavior and an extended moving capture.
