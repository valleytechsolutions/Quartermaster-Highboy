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

# Quartermaster Host Link contract

SYSTEM category `0`, P4-local operations `0x8B` (control) and `0x8C`
(snapshot). Both protocol headers reserve these values under stock SPI v2.
They use the existing authenticated Host Link route, framing and responses
across USB, BLE and the embedded WebUI. No new authentication mechanism is added.

## Requests and results

Existing drive controls and snapshots remain one byte. Credential writes use
the bounded form below. Invalid length/value returns INVALID_ARG;
unknown operations return UNSUPPORTED. Resource/owner conflicts return BUSY;
allocation and serialization failures return ERROR. Successful replies are UTF-8
JSON objects, at most 1023 bytes excluding the transport's own response header.

| Control byte | Action |
| --- | --- |
| 0 | Start a Companion-owned drive |
| 1 | Save and stop |
| 2 | Toggle pause |
| 3 | Toggle ten-minute Quiet |
| 4 | Cycle GPS baud while idle |
| 5, field, value bytes | Replace a credential; an empty value removes it |

A drive-control reply is the summary below; credential writes return page 17. Start/stop are asynchronous: success
confirms the request, not successful recording or saving. Poll `active`,
`running`, `finishing`, `storage_errors` and `message` until the transition ends.
During an active drive only its owner can mutate it. Native-owned sessions are
read-only to Companion. Before enabling a new drive, wait for `active=0`.

| Snapshot byte | Object |
| --- | --- |
| 0 | Summary, schema version 1 |
| 1–8 | Recent alert at index `byte-1`; absent entries are `{}` |
| 9–16 | Recent device at index `byte-9`; absent entries are `{}` |
| 17 | Credential presence and upload capability, schema version 1 |

Summary boolean fields are numeric 0/1: `active`, `running`, `finishing`,
`paused`, `quiet`, `gps`, `gps_online`, `storage`, `wifi`, `ble`, `saturated`.
`owner` is 0 for the device, 1 for Companion and meaningful for active sessions.
Nonnegative counters are `wifi_unique`, `ble_unique`, `rows`, `observations`,
`unlocated`, `alerts`, `storage_errors`, `dropped`, `invalid`, `elapsed_s`,
`baud`, `recent_count` (0–8), `alert_pages` (0–8), `quiet_s`, `gps_errors` and
`alert_suppressed`. `message` is bounded to 95 bytes in the firmware snapshot.
When `gps=1`, `latitude`, `longitude`, `satellites`, `hdop`, `speed_kmh` and
`gps_age_ms` describe the current validated fix. Coordinates are absent when
no fresh fix exists; clients must not retain them as current.

Device objects contain `name`, `address` (canonical six-byte MAC), `source`
(1 Wi-Fi, 2 BLE), signed `rssi`, `channel` and monotonic `received_ms`.
Alert objects also contain `id`, `category`, `reason`, `confidence` (0–2) and
`located` (0/1); located alerts include observation-time coordinates. Names and
reasons are received evidence and must be rendered as text, never markup.
The current UI retains at most eight alerts and eight device rows. Paging reads
live snapshots, not a frozen transaction; preserve selection by alert `id`,
discard duplicates and tolerate new arrivals during a multi-page refresh.

## Credential settings

CONTROL byte 5 is followed by a field byte and 0–256 visible ASCII bytes, without
a terminating NUL. Fields: 0 WiGLE API Name, 1 WiGLE API Token, 2 WDGWars key,
3 Wardrift key. Zero value bytes means explicit removal. Control bytes, embedded
NULs, oversized values, unknown fields and a colon in the WiGLE name are rejected
before storage. Blank replacement forms must not accidentally send removal.

The successful response and STATUS page 17 contain only `version:1`, `present`
(four-bit mask), `available` (0/1), `sites` (0–3; WiGLE requires both bits) and
`upload_supported:false`. Saved keys are never returned, even partially. A saved
key means configured, not online-validated. Failure returns ERROR, not a success
placeholder. Key changes use the same service as the native editor and do not
pause or stop capture. They do not start an upload or change drive ownership.

Host Link authentication and existing transport access checks still apply. No
new authentication or encryption is introduced. Prefer native/USB key entry;
Web/BLE payload confidentiality is not provided by this contract. The embedded
client uses password fields, clears drafts on navigation/close and clears its
request byte buffer after completion. No key values belong in logs, telemetry,
screenshots or session exports.

## Ownership and cancellation

Valid requests renew a 30-second Companion service lease. Host Link disconnect
or lease expiry requests save/stop only for a Companion-owned drive. Cleanup
waits for stock capture and BLE-session shutdown before releasing queues and SD.
If a shutdown acknowledgement fails, `finishing` remains visible while retrying.
A client closing its own active view sends stop and waits for `active=0`;
closing a native-owned read-only view sends no stop command.
If saving reports storage errors, the native and embedded Companion views keep
the result visible until the user explicitly leaves. Idle status clears live
GPS flags; observation-time coordinates remain in saved alerts.

Transport resources remain owned: Wi-Fi WebUI can block Wi-Fi survey and BLE
Companion can block BLE survey. USB Companion is the intended simultaneous
Wi-Fi/BLE control path. A partial receiver state remains visible; no placeholder
claims a receiver started when it is busy.

## Clients and validation

The embedded `quartermaster.mjs` adapter exposes the eight home selections,
keeps polling during navigation, and uses the shared `link.command` contract
for Web/BLE/USB, exposes all native drive controls, GPS quality, error counters,
recent devices and alert details, and dismisses stale UI on disconnect. The
host C test compiles the real handler against cJSON; JavaScript tests cover
parsing/routing and dialog save/read-only/disconnect behavior with fixtures.
These tests do not prove device transport throughput, RF coexistence or SD
durability. Separate external Companion app source was not present, so its
dedicated screen and real BLE/USB/Web sessions still need integration/acceptance.
