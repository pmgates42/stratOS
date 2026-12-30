#!/usr/bin/env bash

set -euo pipefail

PUTTY_SESSION="rpi_3b_plus__bcm2xxx_115200"

if [[ ! -f test.local.ini ]]; then
	cp test.local.ini.example test.local.ini
	echo "Created test.local.ini from test.local.ini.example."
fi

SERIAL_DEVICE_PREFIX="$(python3 -c '
import configparser
import re
import sys
from pathlib import Path

config_path = Path("test.local.ini")
prefix = r"USB\VID_067B&PID_2303"
if config_path.exists():
    config = configparser.ConfigParser(interpolation=None)
    try:
        with config_path.open(encoding="utf-8") as config_file:
            config.read_file(config_file)
        prefix = config.get("serial", "device_instance_prefix", fallback=prefix)
    except (OSError, configparser.Error) as error:
        sys.exit(f"Could not read {config_path}: {error}")

if not re.fullmatch(r"[A-Za-z0-9_&\\-]+", prefix):
    sys.exit("serial.device_instance_prefix must contain only USB instance ID characters.")

print(prefix)
')"

echo "Two Enter presses are needed:"
echo "  1. Press Enter here to launch PuTTY."
echo "  2. In PuTTY, wait for the repeating [APP_TEST] prompt, then press Enter there to start."
read -r -p "Step 1/2 - press Enter in this terminal to launch '${PUTTY_SESSION}'... " _

SERIAL_PORT="$(powershell.exe -NoProfile -NonInteractive -Command '
$devices = @(
    Get-PnpDevice -Class Ports -PresentOnly |
        Where-Object { $_.InstanceId.StartsWith("'"${SERIAL_DEVICE_PREFIX}"'", [System.StringComparison]::OrdinalIgnoreCase) }
)
if ($devices.Count -ne 1) {
    Write-Error "Expected exactly one connected serial adapter matching the configured ID, found $($devices.Count)."
    exit 1
}
if ($devices[0].FriendlyName -notmatch "\((COM[0-9]+)\)$") {
    Write-Error "Could not read a COM port from device name: $($devices[0].FriendlyName)"
    exit 1
}
$serialPort = $Matches[1]
if (-not (Get-Command putty.exe -ErrorAction SilentlyContinue)) {
    Write-Error "putty.exe not found in PATH."
    exit 1
}
Start-Process -FilePath "putty.exe" -ArgumentList @("-load", "'"${PUTTY_SESSION}"'", "-serial", $serialPort, "-sercfg", "115200,8,n,1,N")
$serialPort
' | tr -d '\r')"

if [[ ! "${SERIAL_PORT}" =~ ^COM[0-9]+$ ]]; then
	echo "PuTTY launch did not return a valid serial COM port." >&2
	exit 1
fi

echo "PuTTY launched with session '${PUTTY_SESSION}' on ${SERIAL_PORT}."
echo "Step 2/2 - press Enter in PuTTY when the [APP_TEST] prompt appears."
