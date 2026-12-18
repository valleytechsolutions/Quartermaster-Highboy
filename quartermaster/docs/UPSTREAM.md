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

# Upstream contribution boundary

Quartermaster Highboy is developed as an additive profile on the official [HighCodeh/TentacleOS](https://github.com/HighCodeh/TentacleOS) history. Keep the fork relationship and the vendor baseline commit; a new unrelated Git history would make normal upstream review harder.

The proposed contribution adds `quartermaster/` and its dedicated workflow. Existing stock firmware targets remain separate. Follow the upstream [contribution guide](../../CONTRIBUTING.md): use a feature branch and target `HighCodeh/TentacleOS:dev`. Start any eventual submission as a draft while physical acceptance is pending.

## What reviewers can verify

- The passive Wi-Fi/BLE recorder, UART GPS association, current AP/BLE alert rules, local storage and bounded queues.
- The same 240 × 320 LVGL screens in the native firmware and host simulator, including the supplied boot animation and spyglass.
- Native regression cases, reference classifier cases, UI state checks and independently parsed simulator exports.
- Separate P4/C5 firmware jobs in `.github/workflows/quartermaster.yml`, with read-only repository permissions and pinned action revisions. A workflow file is not evidence of a successful remote run.
- Dependency revisions and preserved licenses, including the AGPL RTL-SDR component linked into the optional receiver functionality of this P4 profile.

## Integration limits

This profile currently uses dedicated P4/C5 applications and its own QMH1 v2 bridge. It is not a stock launcher entry or `.hb` package. Merging the profile would not make it available from the stock application menu. Such integration needs maintainer agreement about radio ownership, the stock bridge, theme/navigation lifecycle, power management and session storage.

No shipped Highboy has been physically tested for this profile. Do not check the upstream PR template's physical-testing item until the arrival checklist has been completed and results recorded. Current software validation is documented in [VALIDATION.md](VALIDATION.md).

An eventual PR description should identify the exact source commit, both build results, native/GUI checks, introduced dependencies and the remaining physical acceptance items. Neither a fork nor a draft submission represents upstream endorsement or a release.
