#!/usr/bin/env bash
set -euo pipefail

PROJECT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${PROJECT_DIR}/build"

printf 'Removing existing build directory: %s\n' "$BUILD_DIR"
cmake -E rm -rf "$BUILD_DIR"

exec "$PROJECT_DIR/build.sh"