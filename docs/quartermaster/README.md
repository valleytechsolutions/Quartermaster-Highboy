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

The spyglass card plays the supplied 46-frame, 5,700 ms boot animation, then
opens an eight-selection home menu adapted to the 240 × 320 display:
**Wardrive, Recon, Logs, Radio, Hardware, Settings, Stats and Node**. The UI follows
the selected stock theme; the original artwork keeps its gold colors. Entry
temporarily selects portrait and exit restores the previous orientation.

The home grid uses evenly spaced icon cards, rounded eight-pixel corners and
one-pixel borders. The selected card uses the theme accent without changing its
size. Settings and Keys share aligned title/detail rows and the same border
treatment. The compact header and alert footer stay visible during navigation.

| Selection | Current behavior |
| --- | --- |
| Wardrive | Start, pause/resume and save; Left/Right cycles drive, devices and GPS views |
| Recon | Drive Alerts, received evidence and stable recent history; standalone Recon is not implemented |
| Logs | Browse completed GPS-located sessions; choose WiGLE, WDGWars or Wardrift; upload with progress, errors and cancellation |
| Radio | Explains that Quartermaster LoRa/RTL-SDR integration is pending and stock apps are separate |
| Hardware | GPS fix, coordinates, quality and errors; the shared header shows receiver availability |
| Settings | Keys, GPS baud, alert sound/Quiet and upload availability |
| Stats | Live current/last-drive counters, drops and storage errors; no historical aggregation |
| Node | Explicitly reports that external-node management is not available |

| Control | Behavior |
| --- | --- |
| Arrows on Home | Select an icon card in the two-column, four-row menu |
| OK on Home | Open the selected destination |
| Back inside a destination | Return Home; recording and alerts continue |
| OK on Wardrive | Start, or open save confirmation |
| Up / Down on Wardrive | Pause/resume / toggle ten-minute Quiet |
| Left / Right on Wardrive | Cycle drive, recent devices and GPS views |
| Up / Down on Recon | Browse the eight most recent alerts; OK toggles Quiet |
| Up / Down then OK in Settings | Select and open an option; baud is locked during capture |
| Back on Home while recording | Confirm save and return to Apps after cleanup |
| Back on Home while idle | Return to Apps |
| Back while booting | Skip the animation |

The capture service continues while navigating within Quartermaster, including
Home and key entry. The header retains recording time and alert count; new alerts
appear in a global six-second banner. Quiet silences sound without hiding alerts.
Explicit pause pauses observations and alerts. Leaving Quartermaster itself still
saves/stops its owned drive; this is not background capture across other stock apps.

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
Wi-Fi recording can continue. Survey scans remain passive. Explicit uploads transmit the selected saved CSV
through an existing stock station connection; Quartermaster does not join
discovered networks or inject packets.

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

Sessions live in eight-hex-digit directories under `/sdcard/quartermaster/`. Located observations go to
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

## Settings → Keys

The key fields match the original Quartermaster: **WiGLE API Name**, **WiGLE API
Token**, **WDGWars API Key** and **Wardrift API Key**. WiGLE is configured only
when both fields are present. Status reports presence, not the saved value.

On Highboy, Up/Down selects a field and OK opens a masked replacement editor.
Arrows choose characters; OK types. The bottom row selects lowercase, uppercase,
symbols, Delete or Save. Back cancels and clears the draft. Left on a saved field
opens removal confirmation. Replacements start empty; old keys are never exposed.
Values are limited to 256 visible ASCII characters; WiGLE API Name cannot contain
a colon. A failed save stays visible and does not report success.

Credentials are stored in the P4 `qm_keys` NVS namespace, separate from microSD
sessions and exports. Only the internal uploader reads the required secret
values; status/Companion replies contain only set/unset flags. Temporary native buffers are cleared after use.
Protection at rest follows the existing firmware's NVS/flash configuration; this
feature does not enable flash encryption. Treat firmware/NVS backups as private.

The embedded Companion's Settings provides masked replacement and two-step
removal through the existing authenticated Host Link contract. Prefer the device
editor or USB for entry: Host Link authentication does not encrypt Web/BLE
payloads. No keys are sent to an external service by these controls.

Saving keys does not contact a provider or schedule a transfer. An explicit
upload from Logs uses those credentials; rejection is shown on the upload screen.
There is no separate online key-validation request.

## Logs → Upload

1. Connect Highboy to the Internet using its stock Wi-Fi station settings before
   opening Quartermaster. Set the desired keys in **Settings → Keys**.
2. Save at least one drive with valid GPS-located observations. Start another
   drive if desired; the finished log remains available while it records.
3. Open **Logs**. Up/Down selects one of four saved sessions; Left returns to the
   first page and Right loads the next page. Each row shows a session ID, UTC file
   modification time and size. Only finalized, readable WiGLE CSV files with a
   successful summary and located rows are eligible; active `.part` files are
   excluded. Pagination is by stable session ID, not newest-first date.
4. OK opens the upload screen. Left/Right selects a provider. Press OK to review
   the destination and OK again to send. The screen shows connecting, bytes sent,
   percentage, awaiting receipt, acceptance or a readable error with HTTP status.
5. Back returns to Logs without cancelling. OK during an active upload cancels
   that upload. Navigation, capture and alerts remain independent. Leaving the
   app requests cancellation of its owned upload and save/stop of its owned drive.

One file is sent to one provider per explicit request. There is no automatic
retry, background queue, delete-after-upload or automatic deduplication skip.
**Accepted** means the service acknowledged receipt, not that leaderboard/map
processing has completed. An unknown receipt after a connection failure must be
checked at the provider before retrying. Cancellation cannot retract a request
already received by the server. Successful receipts are appended to
`upload-<site>.jsonl` in the session folder; original logs are retained. A receipt
save failure stays visible even if the provider accepted the file.

The P4 file worker and C5 network worker run below capture/UI tasks. They stream
224-byte chunks through short SPI requests; TLS never runs in the SPI dispatcher.
The recorder and uploader share a counted SD lease, so stopping either one does
not permit MSC/remount while the other still uses the card. Source files are
revalidated when opened. Allocation, missing credentials, SD failure, busy
ownership, authentication failure, rate limits, oversized files and invalid
replies are explicit errors. Temporary credential buffers are cleared.

Quartermaster opts into passive background scans on an existing STA/APSTA radio,
preserving its mode and connection. Band mismatch and a Companion AP lease remain
busy errors. The ordinary stock Wardrive path retains its previous behavior.
Scanning and TLS share the C5 radio: real scan cadence, upload throughput, heap
and alert latency under load remain hardware acceptance items.

| Provider | Request and receipt contract |
| --- | --- |
| WiGLE | HTTPS Basic API Name:Token; multipart `file` to `/api/v2/file/upload`; JSON `success:true` at HTTP 200 |
| WDGWars | `X-API-Key`; multipart `file` to `/api/upload-csv`; HTTP 200/201/202 with `ok:true`, `success:true` or a job ID |
| Wardrift | `X-API-Key`, `X-File-Name`, raw `text/csv` to `/v1/ingest/signals`; HTTP 200 with explicit acceptance/positive item count, or a duplicate receipt |

WiGLE/WDGWars have a conservative 40 MiB client limit; Wardrift has a 10 MiB
limit. The overall transfer deadline is ten minutes, with a 30-second peer lease
and five-second socket-operation timeout. Bounded JSON responses reject HTML,
truncation, excessive nesting, duplicate top-level keys and contradictory failure
flags. Raw response bodies and credentials are not shown or logged.

Endpoints are fixed HTTPS origins, with the existing ESP-IDF certificate bundle
and hostname checks, no redirects and no insecure fallback. The existing C5
profile has `CONFIG_MBEDTLS_HAVE_TIME_DATE` disabled because it lacks synchronized
wall-clock time; this change preserves that platform policy and does not claim
certificate date validation. Device-clock synchronization and a platform-wide
TLS date-policy change are outside this upload implementation.

Request references: [WiGLE Android client](https://github.com/wiglenet/wigle-wifi-wardriving),
[WDGWars API guide](https://www.wdgwars.pl/press), and the existing Quartermaster
Wardrift uploader. Wardrift's public server schema could not be independently
confirmed; its adapter and receipt fixtures follow the current Quartermaster
contract. No real credentials or records were sent to any provider during tests.
Live-service acceptance remains required for all three providers.

The simulator exercises the same masked editor and validation, but only keeps
configured/unconfigured flags for that run; it does not persist credentials or
contact upload sites. It reads real local fixture CSVs and simulates responses
through the same receipt parser. Use synthetic keys when testing. Keyboard typing, Ctrl+V,
Backspace and Ctrl+Enter (Save) supplement the device-style arrow controls.

## Companion

**Apps → Quartermaster** in the embedded Companion uses the same eight home
selections and provides start/save-stop,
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
recorder, classifier and renderer. `--stock` selects the stock home menu and destinations. `--home-exercise`
checks recording and alerts across navigation plus key entry/removal.
`--upload-exercise` covers all three simulated providers, error paths and
cancellation while a second drive continues recording. Native launcher/resource behavior is separately exercised with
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
