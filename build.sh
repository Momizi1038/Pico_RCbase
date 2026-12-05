#!/usr/bin/env bash
set -euo pipefail

pause_on_error() {
    local status=$?
    if (( status != 0 )) && [[ -t 0 ]]; then
        printf '\nBuild failed (exit code %s). Press Enter to close this terminal...' "$status" >&2
        read -r _ || true
    fi
    exit "$status"
}
trap pause_on_error EXIT

PROJECT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${PROJECT_DIR}/build"
export PICO_SDK_PATH="${PROJECT_DIR}/../pico/pico-sdk"

printf 'Configuring Raspberry Pi Pico 2 W build...\n'
cmake -S "$PROJECT_DIR" -B "$BUILD_DIR" -DPICO_BOARD=pico2_w

printf 'Building project...\n'
cmake --build "$BUILD_DIR" --parallel

printf 'Build complete: %s/Motor_Control_test.uf2\n' "$BUILD_DIR"
WINDOWS_BUILD_DIR="$(wslpath -w "$BUILD_DIR")"
if explorer.exe "$WINDOWS_BUILD_DIR"; then
    :
else
    explorer_status=$?
    printf 'Build succeeded, but explorer.exe returned exit code %s.\n' "$explorer_status" >&2
fi
