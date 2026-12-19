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

# Quartermaster Highboy

Quartermaster now opens from the stock **Apps → Quartermaster** launcher. The
P4 application uses TentacleOS services and the stock C5 protocol. Read the
[canonical app guide](../docs/quartermaster/README.md) for controls, GPS wiring,
assets installation, Companion behavior and current limitations.

This branch is a hardware-unverified development candidate based on official
TentacleOS `dev` at `f2848e37b1502b3c82f28ba5e9e6530bc37bea61`. Build the normal
`firmware_p4` / `firmware_c5` targets; `quartermaster/p4` and `quartermaster/c5`
retain the earlier standalone experiment and are not the stock app.

## Simulator

The Windows package's **Start Quartermaster Simulator.cmd** opens the five-page
stock presentation with synthetic inputs. Enter starts/stops, arrows navigate,
G toggles simulated GPS and closing the window saves the simulated session.
The title labels the data as simulated; it never scans computer radios.

To build on Windows:

```powershell
./quartermaster/tools/build.ps1 -Target sim -Tooling C:/path/to/simulator-dependencies
ctest --test-dir quartermaster/sim/build --output-on-failure
./quartermaster/sim/build/quartermaster_highboy_sim.exe --demo --stock
```

Dependencies: LVGL 9.4.0 at `c016f72d4c125098287be5e83c0f1abed4706ee5`,
SDL2 2.32.10 and a compatible native C/C++ toolchain. The helper accepts explicit
compiler, CMake and Ninja paths. Linux uses system SDL2/cJSON development
packages and `cmake -S quartermaster/sim -B quartermaster/sim/build
-DQM_LVGL_DIR=/path/to/lvgl` followed by build and CTest.

`--headless --stock --exercise --output sessions` exercises drive controls and
save/cancel. `--headless --stock --demo --gps-lost --run-ms 10000` exercises
unlocated recording. `tools/check_exports.py` independently parses saved files.
`--snapshot image.bmp --snapshot-ms 8000 --page 2` captures a rendered page.
Legacy `--radio-demo` / `--radio-exercise` cannot be combined with `--stock`.

| Drive | Alerts |
| --- | --- |
| ![Drive](docs/screenshots/drive.png) | ![Alerts](docs/screenshots/alerts.png) |

The renderer is shared with the device. Desktop input/radio replay does not
emulate the stock launcher, SPI bus, battery, GPIO or actual receiver timing.
Host lifecycle tests compile the native wrapper/service separately with mocks.

## Development and submission

- [App architecture, hardware contract and deployment](../docs/quartermaster/README.md)
- [Host Link commands](../docs/host_link/quartermaster-commands.md)
- [Validation and arrival checklist](docs/VALIDATION.md)
- [Upstream review scope](docs/UPSTREAM.md)
- [Alert reference](docs/ALERTS.md)
- [Licenses and provenance](docs/THIRD_PARTY.md)
