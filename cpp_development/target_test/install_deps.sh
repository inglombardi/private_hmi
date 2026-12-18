#!/usr/bin/env bash
set -euo pipefail

if [[ ${EUID:-$(id -u)} -ne 0 ]]; then
    if ! command -v sudo >/dev/null 2>&1; then
        echo "Run this script as root or install sudo first." >&2
        exit 1
    fi
    SCRIPT_PATH="$(readlink -f "${BASH_SOURCE[0]}")"
    exec sudo bash "$SCRIPT_PATH" "$@"
fi

if [[ -r /etc/os-release ]]; then
    # shellcheck disable=SC1091
    . /etc/os-release
else
    ID=unknown
fi

case "${ID:-unknown}" in
    opensuse*|sles)
        zypper --non-interactive install \
            gcc-c++ make cmake pkg-config libhidapi-devel usbutils
        ;;
    ubuntu|debian|linuxmint)
        apt-get update
        apt-get install --yes \
            build-essential make cmake pkg-config libhidapi-dev usbutils
        ;;
    *)
        echo "Unsupported Linux distribution: ${ID:-unknown}" >&2
        echo "Install C++17 compiler, make, CMake, pkg-config, HIDAPI and usbutils manually." >&2
        exit 2
        ;;
esac

echo "Dependencies installed. Use 'make logic-test' for offline checks."
echo "Use 'make button-test' to build the hardware test; USB access must also be available."
