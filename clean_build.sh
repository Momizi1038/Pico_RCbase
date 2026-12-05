#!/usr/bin/env bash
set -euo pipefail

pause_on_error() {
    local status=$?
    if (( status != 0 )) && [[ -t 0 ]]; then
        printf '\nClean build failed (exit code %s). Press Enter to close this terminal...' "$status" >&2
        read -r _ || true
    fi
    exit "$status"
}
trap pause_on_error EXIT

PROJECT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${PROJECT_DIR}/build"
export PICO_SDK_PATH="${PROJECT_DIR}/../pico/pico-sdk"

printf 'Removing existing build directory: %s\n' "$BUILD_DIR"
cmake -E rm -rf "$BUILD_DIR"

exec "$PROJECT_DIR/build.sh"