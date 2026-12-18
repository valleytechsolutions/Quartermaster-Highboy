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

# Preparation validation

The checks below were run locally on Windows on 2026-12-18. The current update adds wardrive sampling/policy corrections and the refined dashboard/alert screens. Four native test suites pass. Linux CI is configured but has not yet run remotely. No Highboy was connected and neither processor was flashed.

| Check | Observed result |
| --- | --- |
| ESP32-P4 firmware | ESP-IDF v6.1 build passed; application 1,581,184 bytes in a 3,145,728-byte app slot |
| ESP32-C5 firmware | ESP-IDF v6.1 build passed; application 1,355,024 bytes in a 3,145,728-byte app slot |
| Windows simulator | MinGW GCC 5.1.0 / SDL2 2.32.10 / LVGL 9.4.0 build passed; compiler runtime linked statically |
| Shared-core tests | Passed unlocated sampling/fix transitions, qualifying sighting gates, continuous-presence deduplication and out-of-order rejection; GPS checksum/freshness/history/fix loss/clock rollover; alert evidence/deduplication; pause; malformed BLE; CRC corruption; CSV quoting; partial-file recovery/no-overwrite; device-cache bound |
| UI regression tests | Passed visible Quiet countdown, stable history during new alerts, new-session text reset, pause/BLE/storage states, save-dialog reset and input guard during saving |
| Alert reference | 1,945 current Python-reference cases passed; every current vendor prefix plus changed/negative rules |
| Radio core | Passed LoRa length/header bounds, spectrum frequency/level, ADS-B CRC and arbitrary IQ chunk boundaries; alert gates/re-alert/Quiet rollover/burst tests |
| Radio GUI exercise | Passed receiver start/stop, LoRa preset change and spectrum-to-ADS-B mode change through UI key handlers; two decoded synthetic aircraft |
| GUI control exercise | Passed start, quiet, pause/resume, stop confirmation and cancellation, the original five drive/settings pages, idle GPS baud change, save, and second session |
| Independent export parsing | Two exercised sessions: 30 geotagged rows and six alert records; radio exercise: 70 geotagged rows, 14 alerts and 207 radio records; latest no-GPS wardrive exercise: 20 unlocated observations, zero geotagged rows, four alerts and no radio records |
| Artwork | Source hashes retained; 46 animation frames, 5,700 ms, converted GIF payload 247,234 bytes |
| Native-size visual review | Boot, Drive, Alerts, GPS fix, GPS absent, Settings, LoRa, spectrum and ADS-B rendered and inspected at 240 × 320 |
| Dependencies | Prepared simulator depends on Windows system libraries plus the bundled SDL2.dll; no ESP-IDF/Python/compiler runtime installation is required to launch it |

Firmware build logs contain upstream CMake component-include advisories and Kconfig deprecation notices. The final application compilation passed. The reused vendor SX1262 source produced an unused `calibrate_image` function warning during the expanded build; no vendor code was altered to hide it. This is local build/test evidence, not a claim that repository CI or physical acceptance passed.

## Arrival acceptance sequence

1. Record board/processor/flash revisions and the actual battery label. Obtain the vendor recovery images and back up both processors, partition tables and application slots.
2. Verify the power path and confirmed stock charging behavior. This preview intentionally disables charging and USB power output, and has no full stock power menu. Begin with a charged battery and supervised bench power.
3. Select a restoration/flash procedure from the observed layout. Install the matching P4/C5 pair only after that check. Confirm that the original firmware can be restored.
4. Compare the physical screen with the simulator: portrait orientation, gold/cream colors, boot duration, readable text, all six keys, confirmation/cancellation, no panel corruption during radio activity.
5. Confirm UART3 GPIO12 on the delivered board, then connect GPS TX, 3.3 V and GND. Check an outdoor fix, baud changes, invalid/no-fix sentences, antenna removal and reconnection. PPS and GPS command TX remain unused.
6. Use known test access points on 2.4 and 5 GHz and controlled BLE beacons. Compare counts, channels, RSSI and queue-drop counters with an independent receiver. Test Wi-Fi and BLE together before making coexistence claims.
7. Exercise a known watchlist rule and representative benign recorded advertisements. Check evidence text, first-hit/repeat-sighting behavior, fixed-device deduplication, mobile re-alerting after absence, audible tone, quiet mode, pause/resume and alert history while recording continues.
8. Stop normally, inspect CSV/JSON/summary files, then test SD removal/full-card behavior with disposable test media. Perform an interrupted-write/recovery test only after normal saves work. Never claim a successful save based only on visible counters.
9. Test C5 restart, bridge loss/recovery, GPS loss, low-battery handling and shutdown/restoration. Observe amplifier behavior around startup, quiet toggling and lost host communication.
10. Test LoRa against a known transmitter on a matching preset, with and without a drive; verify packet lengths, RF metadata, logging, stop/restart and display reliability.
11. Test the generic RTL2832U/R820T2 through a powered USB host adapter. Verify USB mux acknowledgment, dongle acceptance, spectrum, known ADS-B reception, hotplug failures and stop/restart. USB power output remains disabled.
12. Run an extended supervised capture and compare heap, queue drops, saved rows and alert counts. Then evaluate a moving drive: the current AP sweep-start geotag approximation must be measured before calling location accuracy acceptable.

Outstanding acceptance includes real radio coexistence, reception coverage, moving GPS accuracy, SD durability, audio level/pop behavior, thermal/battery readings, display bus reliability and endurance. LoRa and RTL-SDR are compiled receive candidates; USB routing/power, actual dongle identity, throughput and radio concurrency remain unverified.
