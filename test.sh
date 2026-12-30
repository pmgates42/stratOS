#!/usr/bin/env bash

set -euo pipefail

APP_NAME="sched_rate_test"
APPS_CONFIG="test_apps/apps.json"
PLATFORM="bcm2xxx"
SKIP_BUILD=false

if [[ $# -gt 0 ]]; then
	APP_NAME="$1"
	shift
fi

BUILD_ARGS=()
while [[ $# -gt 0 ]]; do
	case "$1" in
		--apps-config|--app-config)
			APPS_CONFIG="$2"
			shift 2
			;;
		--platform)
			PLATFORM="$2"
			shift 2
			;;
		--skip-build)
			SKIP_BUILD=true
			shift
			;;
		*)
			BUILD_ARGS+=("$1")
			shift
			;;
	esac
done

if [[ "${SKIP_BUILD}" != true ]]; then
	python3 strat_build.py "${APP_NAME}" --apps-config "${APPS_CONFIG}" --platform "${PLATFORM}" "${BUILD_ARGS[@]}"
fi

SRC_DIR="build/bcm2xxx"
IMG_PATH="${SRC_DIR}/kernel8.img"
ELF_PATH="${SRC_DIR}/kernel8.elf"

if [[ ! -f "${IMG_PATH}" || ! -f "${ELF_PATH}" ]]; then
	echo "Expected build outputs not found in ${SRC_DIR}" >&2
	exit 1
fi

WIN_IMG_PATH="$(wslpath -w "${IMG_PATH}")"
WIN_ELF_PATH="$(wslpath -w "${ELF_PATH}")"

powershell.exe -NoProfile -Command '
$drive = Get-CimInstance Win32_LogicalDisk |
    Where-Object { $_.DeviceID -eq "D:" }
if (-not (Test-Path -LiteralPath "D:\")) {
    if ($null -eq $drive) {
        Write-Error "D:\ is not available; Windows has no D: drive."
    } elseif (($drive.DriveType -eq 2) -and [string]::IsNullOrWhiteSpace($drive.FileSystem)) {
        Write-Error "D: is assigned to a removable device, but Windows reports no mounted media or filesystem."
    } else {
        Write-Error "D:\ exists as a drive letter but is not accessible."
    }
    exit 1
}
'
powershell.exe -NoProfile -Command "Copy-Item -LiteralPath '${WIN_IMG_PATH}' -Destination 'D:\\kernel8.img' -Force"
powershell.exe -NoProfile -Command "Copy-Item -LiteralPath '${WIN_ELF_PATH}' -Destination 'D:\\kernel8.elf' -Force"

echo "Copied kernel8.img and kernel8.elf to D:\\"
bash ./launch_serial.sh