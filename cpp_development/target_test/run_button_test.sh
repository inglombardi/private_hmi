#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
make -C "$SCRIPT_DIR" button-test
exec "$SCRIPT_DIR/build/delcom_safety_button_button_test" "$@"
