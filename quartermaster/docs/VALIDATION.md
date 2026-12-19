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

# Stock-app validation and arrival acceptance

Software checks were run on Windows on 2026-12-19 against the native app based
on official `dev` commit `f2848e37b1502b3c82f28ba5e9e6530bc37bea61`.
No Highboy was connected and neither processor was flashed. Host mocks and
successful compilation do not establish physical receiver, GPS or SD behavior.

| Check | Observed result |
| --- | --- |
| Stock P4 / C5 | Both ESP-IDF v6.1 applications compiled and linked in the normal firmware projects, including application, bootloader, partition table and assets |
| Native test suites | Seven passed: recorder/storage/GPS, 1,945 alert-reference cases, legacy radio core, shared renderer, native service, native lifecycle wrapper, real Host Link handler |
| Service lifecycle | Copied capture/GPS hints; BLE byte order and stale callbacks; pause/resume; Quiet; foreign radio ownership; allocation, SD, capture and write failures; disconnect/lease expiry; delayed BLE shutdown before resource release |
| Native UI | Portrait entry from either orientation and restoration; boot replay; five-page navigation; theme changes; save/cancel; wait for cleanup; foreign owner; screen allocation failure; idempotent stop |
| Host Link | Real cJSON handler serialization, summary/alert/device paging, control mapping, invalid requests, bounded output, busy ownership and allocation failures |
| Companion adapter | Six Node tests passed: validated replies/controls, save-on-close, read-only native-owner close, disconnect dismissal and failed-save visibility |
| Static compiler evidence | Six build-evidence unit tests passed, including Windows compile-database paths; runtime heap/stack measurements remain pending |
| Simulator control exercise | Start, Quiet, pause/resume, save confirmation/cancel, page navigation, idle baud change and a second session passed |
| Independent file validation | Two exercised drive sessions: 25 located rows and five alerts. GPS-loss session: 20 unlocated observations, zero located rows and four alerts. No stock-profile radio records were synthesized |
| Artwork | Original source hashes retained; 46 frames, 5,700 ms; converted GIF 247,234 bytes |
| Visual inspection | Boot, Drive and long-evidence Alerts rendered and inspected at 240 × 320; source screenshots are explicitly simulated |

The workflow builds the **stock** `firmware_p4` and `firmware_c5` targets and runs
the native/Companion tests and export checks. Consult the actual run for its
result; configuring a workflow does not establish that CI passed. Each prepared
package includes exact binary sizes/hashes and static memory/compiler evidence
in `manifest.json` and `firmware/*/build-evidence.json`.

Local build fixes retain exact dependency/hash guards and normal partition
layouts. LF SDK/component checkouts avoid Windows newline transformations;
response files avoid command-length limits, private interpreter include paths
are portable in those files, and the asset converter checks its pinned script
with Python SHA-256. No source or signature verification is disabled.
Upstream warnings remain visible in build logs; this is not a warning-free
claim or a measurement of device performance.

## Implemented versus outstanding

The native launcher entry, five-page wardrive app, stock service adapter,
Companion firmware commands and embedded browser controls are implemented.
The original boot animation requires the matching P4 assets installation.
Stock charging/power services are retained.

Quartermaster-specific LoRa/RTL-SDR pages, shared-session logging and controls
have not been connected to this native app. Existing stock radio apps are
separate. The previous standalone radio experiment and tests remain for future
integration; they do not prove the generic RTL2832U/R820T2 works on Highboy.

External Companion client source was not present in the checkout. Its dedicated
Quartermaster screen remains an implementation item. The embedded adapter uses
the common Web/BLE/USB interface, but physical transport sessions, radio
contention and disconnect timing still require a device. A source fixture is
not a parity claim for an untested external client.

## Arrival acceptance

1. Identify delivered board/silicon/flash and battery revisions. Obtain vendor
   recovery images and back up both processors, layout and active application.
2. Use the existing guarded stock deployment workflow after those checks. Match
   P4/C5 versions and install the P4 assets for the boot GIF. Confirm restoration.
3. Open Apps → Quartermaster, skip/replay boot, exercise all keys and pages,
   change stock themes, and enter/exit from both orientations. Repeat entry/exit
   around running, paused, saving and failed sessions; inspect for stale timers.
4. Verify GPIO12/UART3 on the delivered board, then connect GPS TX, 3.3 V and
   GND. Leave GPS RX/PPS unused. Test ATGM336H NMEA, each intended baud, outdoor
   fix, stale/invalid data, antenna loss and reconnection.
5. Compare known 2.4/5 GHz access points and BLE beacons with an independent
   receiver. Measure scan gaps, queue drops and location timing while moving.
   Exercise busy radios, C5 restart/loss, and simultaneous Wi-Fi/BLE reception.
6. Exercise watchlist and representative recorded advertisements. Confirm
   evidence, repeat policy, Quiet, pause, suppression, history and audible chime.
   Check speaker-busy behavior without losing the saved alert.
7. Verify normal save files against counters. Test full-card, write failure and
   interrupted-file recovery with disposable media. Confirm MSC/remount stays
   blocked until session cleanup releases SD ownership.
8. Test embedded Companion over Web, USB and BLE, including busy transport-owned
   radios, close while saving, reconnect, lease expiry, native/remote ownership
   and a drive continuing after a read-only remote view closes.
9. Run an extended supervised capture; measure heap/stack, thermal and power
   behavior, SD durability, alert volume and moving GPS accuracy. Record actual
   results before marking physical acceptance or upstream PR checkboxes complete.
