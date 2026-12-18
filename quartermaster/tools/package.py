# Copyright (c) 2025 HIGH CODE LLC
#
# TentacleOS is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# TentacleOS is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with TentacleOS. If not, see <https://www.gnu.org/licenses/>.

"""Package built Quartermaster candidates without flashing or publishing."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import zipfile

ROOT = Path(__file__).resolve().parents[1]
VENDOR = ROOT.parent

def copy(source, destination):
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, destination)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--tooling', type=Path, required=True)
    parser.add_argument('--compiler', type=Path, required=True)
    parser.add_argument('--idf', type=Path, required=True)
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    for name in ('quartermaster_highboy_sim.exe', 'SDL2.dll'):
        copy(ROOT/'sim/build'/name, output/'simulator'/name)
    for test in ('qm_core_tests.exe','qm_alert_reference_tests.exe','qm_radio_tests.exe','qm_ui_tests.exe'):
        copy(ROOT/'sim/build'/test, output/'verification'/test)
    for target in ('p4', 'c5'):
        build = ROOT/target/'build'
        names = [f'quartermaster_highboy_{target}.bin', f'quartermaster_highboy_{target}.elf',
                 'bootloader/bootloader.bin', 'partition_table/partition-table.bin',
                 'ota_data_initial.bin', 'flasher_args.json', 'flash_args']
        for name in names:
            copy(build/name, output/'firmware'/target/name)
        copy(ROOT/target/'sdkconfig', output/'firmware'/target/'sdkconfig.built')
        if (ROOT/target/'dependencies.lock').exists():
            copy(ROOT/target/'dependencies.lock',output/'firmware'/target/'dependencies.lock')
        copy(ROOT/f'{target}-build.log', output/'verification'/f'{target}-build.log')
    copy(ROOT/'sim-build.log', output/'verification/sim-build.log')
    copy(ROOT/'tests-final.log',output/'verification/native-tests.log')
    copy(ROOT/'README.md', output/'README.md')
    for path in (ROOT/'docs').rglob('*'):
        if path.is_file(): copy(path, output/'docs'/path.relative_to(ROOT/'docs'))
    copy(ROOT/'assets/quartermaster.conf.example', output/'quartermaster.conf.example')
    for path in (ROOT/'assets').rglob('*'):
        if path.is_file(): copy(path, output/'assets'/path.relative_to(ROOT/'assets'))
    copy(VENDOR/'LICENSE', output/'licenses/TentacleOS-GPL.txt')
    copy(args.tooling/'lvgl/LICENCE.txt', output/'licenses/LVGL-MIT.txt')
    copy(args.tooling/'SDL2-2.32.10/LICENSE.txt', output/'licenses/SDL2-zlib.txt')
    copy(args.idf/'LICENSE', output/'licenses/ESP-IDF.txt')
    copy(ROOT/'p4/managed_components/esp_rtl_sdr/LICENSE', output/'licenses/RTL-SDR-AGPL-3.0.txt')
    copy(ROOT/'p4/managed_components/espressif__usb/LICENSE', output/'licenses/USB-Host-Apache-2.0.txt')
    for name in ('gcc','mingw-w64','winpthreads'):
        for path in (args.compiler/'licenses'/name).rglob('*'):
            if path.is_file(): copy(path, output/'licenses/runtime'/name/path.relative_to(args.compiler/'licenses'/name))
    for name in ('LICENSE','UPSTREAM_CREDITS.md','firmware-notices.txt'):
        copy(ROOT/'components/Core/qm_classifier/ported'/name, output/'licenses/quartermaster-esp'/name)
    notice=(VENDOR/'firmware_p4/components/Drivers/pins/board_pins.c').read_text(encoding='utf-8').split('#include',1)[0].strip()
    launcher = """$ErrorActionPreference='Stop'
$location=Join-Path $PSScriptRoot 'simulator'
Start-Process -FilePath (Join-Path $location 'quartermaster_highboy_sim.exe') -ArgumentList '--demo --radio-demo' -WorkingDirectory $location -WindowStyle Normal
"""
    shell_notice='\n'.join('#'+line[2:] if line.startswith('//') else line for line in notice.splitlines())
    command_notice='\n'.join('rem'+line[2:] if line.startswith('//') else line for line in notice.splitlines())
    (output/'launch-simulator.ps1').write_text(shell_notice+'\n\n'+launcher,encoding='utf-8')
    (output/'Start Quartermaster Simulator.cmd').write_text('@echo off\n'+command_notice+'\npowershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File "%~dp0launch-simulator.ps1"\n',encoding='utf-8')
    for target in ('p4','c5'):
        if (ROOT/target/'dependencies.lock').exists():
            (output/'firmware'/target/'dependencies.lock.license').write_text(notice+'\n',encoding='utf-8')
    (output/'manifest.json.license').write_text(notice+'\n',encoding='utf-8')
    (output/'quartermaster-highboy-source.zip.license').write_text(notice+'\n',encoding='utf-8')
    skip = {'build', 'managed_components', 'dist', '__pycache__'}
    sources = [path for path in ROOT.rglob('*') if path.is_file() and not any(part in skip for part in path.relative_to(ROOT).parts)
               and path.name not in ('sdkconfig','sdkconfig.old','dependencies.lock') and path.suffix != '.log']
    vendor_sources = [VENDOR/'LICENSE',VENDOR/'README.md',VENDOR/'CONTRIBUTING.md',VENDOR/'CODING_STANDARDS.md',VENDOR/'.github/workflows/quartermaster.yml']
    for target, names in [('p4', ('pins','sys_prio','i2c_init','husb320','bq25896','sx1262','spi')), ('c5', ('pins','sys_prio'))]:
        for name in names:
            vendor_sources.extend(path for path in (VENDOR/f'firmware_{target}/components/Drivers'/name).rglob('*') if path.is_file())
    gps = VENDOR/'firmware_p4/components/Service/wardrive'
    vendor_sources += [gps/'wardrive_gps.c', gps/'include/wardrive_gps.h']
    for dependency in ('esp_rtl_sdr','espressif__usb'):
        vendor_sources.extend(path for path in (ROOT/'p4/managed_components'/dependency).rglob('*') if path.is_file() and '.git' not in path.parts)
    sources += [ROOT/target/'dependencies.lock' for target in ('p4','c5') if (ROOT/target/'dependencies.lock').exists()]
    for name in ('pins','sys_prio','i2c_init','husb320','bq25896','sx1262','spi'):
        vendor_sources.extend(path for path in (VENDOR/'docs'/name).rglob('*') if path.is_file())
    with zipfile.ZipFile(output/'quartermaster-highboy-source.zip','w',zipfile.ZIP_DEFLATED) as archive:
        for path in sources + vendor_sources:
            archive.write(path, path.relative_to(VENDOR).as_posix())
        for target in ('p4','c5'):
            if (ROOT/target/'dependencies.lock').exists():
                archive.writestr(f'quartermaster/{target}/dependencies.lock.license',notice+'\n')
    hashes = {path.relative_to(output).as_posix():hashlib.sha256(path.read_bytes()).hexdigest()
              for path in sorted(output.rglob('*')) if path.is_file() and path != output/'manifest.json'}
    source_hashes = {path.relative_to(VENDOR).as_posix():hashlib.sha256(path.read_bytes()).hexdigest() for path in sources+vendor_sources}
    manifest = {'status':'hardware-unverified-development-preview','vendor_base':'d52521c5c0ee61c44200503ec56a3fd70c8f9728',
                'classifier_base':'e294de051a24bdd1b1630ee45eab9400db7c3398',
                'rtl_sdr_base':'4b8499ad0c70a077587eb259a5bb02e704f8fe4f','wire_version':2,
                'idf':'6.1','lvgl':'9.4.0','sdl':'2.32.10','files_sha256':hashes,'source_sha256':source_hashes}
    (output/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    print(f'Packaged {len(hashes)} files and {len(source_hashes)} source files into {output}')

if __name__ == '__main__':
    main()
