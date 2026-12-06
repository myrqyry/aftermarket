#!/usr/bin/env bash
set -euo pipefail
# Uses existing local builds, and Timeline's header-only production dispatcher.
# No install, private model copying, network, or real OBS profile mutation.
repo="$(cd "$(dirname "$0")/../.." && pwd)"
sight="$(realpath "${1:?Sight repository}")"
model="$(realpath "${2:?Generated portable rig}")"
old="$(realpath "${3:?Portable rig without social gestures}")"
timeline="$(realpath "${4:-$repo/../timeline}")"
build="${AFTERMARKET_BUILD_DIR:-$repo/build}"
sight_build="${SIGHT_BUILD_DIR:-$sight/build-verified}"
work="$(mktemp -d /tmp/am-avatar-actions.XXXXXX)"
trap 'rm -f "$work/probe"; rmdir "$work"' EXIT
g++ -std=c++20 -O2 -fPIC -I"$repo/src" -I"$timeline/src" -I/usr/local/include/obs -I/usr/include/obs \
    $(pkg-config --cflags Qt6Widgets Qt6Svg) "$repo/tests/native/avatar-actions-integration.cpp" \
    "$repo/src/native-action-bridge.cpp" "$repo/src/source-actions.cpp" "$build/libaugmentation.a" \
    $(pkg-config --libs Qt6Widgets Qt6Svg) -lobs -lobs-frontend-api -o "$work/probe"
LD_LIBRARY_PATH="$sight_build/semantic-test-runtime:$sight_build:${LD_LIBRARY_PATH:-}" \
    timeout 75s "$work/probe" "$sight_build/live-latent-lab-sight.so" "$sight/data" "$model" "$old"
