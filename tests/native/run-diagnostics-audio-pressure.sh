#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
: "${DIAG_SIGHT_MODULE:?}" "${DIAG_SIGHT_DATA:?}" "${DIAG_SIGHT_WARP:?}" "${DIAG_SIGHT_RUNTIME:?}"
: "${DIAG_SOUND_MODULE:?}" "${DIAG_SOUND_DATA:?}" "${DIAG_DAC_HELPER:?}" "${DIAG_DAC_MODELS:?}"
: "${DIAG_IMAGE:?}" "${DIAG_MODEL:?}" "${DIAG_FLOW:?}"
root=$(mktemp -d /tmp/am-diagnostics-pressure.XXXXXX); echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
stage(){ local name="$1" module="$2" data="${3:-}"; mkdir -p "$cfg/plugins/$name/bin/64bit"; cp "$module" "$cfg/plugins/$name/bin/64bit/$name.so"; if [[ -n "$data" ]]; then ln -s "$(realpath "$data")" "$cfg/plugins/$name/data"; fi; }
stage aftermarket "${1:-$repo/build/aftermarket.so}"
stage live-latent-lab-sight "$DIAG_SIGHT_MODULE" "$DIAG_SIGHT_DATA"
cp "$DIAG_SIGHT_WARP" "$cfg/plugins/live-latent-lab-sight/bin/64bit/libsight-longpipe-cuda-warp.so"
stage live-latent-lab-sound "$DIAG_SOUND_MODULE" "$DIAG_SOUND_DATA"
mkdir -p "$cfg/plugins/pressure-probe/bin/64bit" "$cfg/plugin_config/aftermarket" "$root/lease"
chmod 700 "$root/lease"
printf '[General]\nFirstRun=true\nConfirmOnExit=false\n' >"$cfg/user.ini"
printf '{"enabled":true,"motion":false,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
g++ -std=c++17 -fPIC -shared "$repo/tests/native/diagnostics-audio-pressure-probe.cpp" -o "$cfg/plugins/pressure-probe/bin/64bit/pressure-probe.so" $(pkg-config --cflags --libs Qt6Widgets) -I/usr/local/include/obs -I/usr/include/obs -lobs -lobs-frontend-api
launcher=(); if [[ -n "${OBS_TEST_SYSTEM_PLUGIN_DIR:-}" ]]; then launcher=(bwrap --bind / / --ro-bind "$OBS_TEST_SYSTEM_PLUGIN_DIR" "${OBS_TEST_SYSTEM_PLUGIN_TARGET:-/usr/lib/x86_64-linux-gnu/obs-plugins}" --); fi
set +e
timeout 55s xvfb-run -a -s '-screen 0 1440x900x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 LD_LIBRARY_PATH="$DIAG_SIGHT_RUNTIME${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" DIAG_ROOT="$root" LLL_GPU_INIT_LOCK_DIR="$root/lease" LLL_GPU_ADAPTIVE_CADENCE=1 LLL_GPU_AUDIO_PRIORITY=0 SIGHT_ONNX_DEVICE=cuda SIGHT_LONGPIPE_CUDA_WARP=1 "${launcher[@]}" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?;set -e
grep -E 'PRESSDIAG |transport reason=|Number of memory leaks:' "$root/obs.log" || true
echo "OBS_EXIT=$rc"
[[ "$rc" == 0 && $(grep -c 'PRESSDIAG .*=[1]$' "$root/obs.log") == 13 ]]
! grep -q 'PRESSDIAG .*=[0]$' "$root/obs.log"
