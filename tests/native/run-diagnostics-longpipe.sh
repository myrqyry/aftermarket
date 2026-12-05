#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
: "${DIAG_SIGHT_MODULE:?}" "${DIAG_SIGHT_DATA:?}" "${DIAG_SIGHT_WARP:?}" "${DIAG_SIGHT_RUNTIME:?}"
: "${DIAG_IMAGE:?}" "${DIAG_MOVED:?}" "${DIAG_MODEL:?}" "${DIAG_FLOW:?}"
module="$(realpath "${1:-$repo/build/aftermarket.so}")"
mode="${2:-0}"
[[ "$mode" == 0 || "$mode" == 1 || "$mode" == retry ]]
# Explicit isolated one-shot collision probe, never an installed plugin.
if [[ "$mode" == retry ]]; then
 : "${DIAG_LEASE_PROBE:?absolute path to test-only Sight lease collision source}"
fi
root=$(mktemp -d /tmp/am-diagnostics-longpipe.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
sight="$cfg/plugins/live-latent-lab-sight/bin/64bit"
mkdir -p "$sight" "$cfg/plugins/aftermarket/bin/64bit" "$cfg/plugins/longpipe-probe/bin/64bit" "$cfg/plugin_config/aftermarket"
cp "$module" "$cfg/plugins/aftermarket/bin/64bit/aftermarket.so"
cp "$DIAG_SIGHT_MODULE" "$sight/live-latent-lab-sight.so"
cp "$DIAG_SIGHT_WARP" "$sight/libsight-longpipe-cuda-warp.so"
ln -s "$(realpath "$DIAG_SIGHT_DATA")" "$cfg/plugins/live-latent-lab-sight/data"
printf '[General]\nFirstRun=true\nConfirmOnExit=false\n' >"$cfg/user.ini"
printf '{"enabled":true,"motion":false,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
g++ -std=c++17 -fPIC -shared "$repo/tests/native/diagnostics-longpipe-probe.cpp" -o "$cfg/plugins/longpipe-probe/bin/64bit/longpipe-probe.so" $(pkg-config --cflags --libs Qt6Widgets) -I/usr/local/include/obs -I/usr/include/obs -lobs -lobs-frontend-api
launcher=()
if [[ -n "${OBS_TEST_SYSTEM_PLUGIN_DIR:-}" ]]; then
 launcher=(bwrap --bind / / --ro-bind "$OBS_TEST_SYSTEM_PLUGIN_DIR" "${OBS_TEST_SYSTEM_PLUGIN_TARGET:-/usr/lib/x86_64-linux-gnu/obs-plugins}" --)
fi
reserve=256
denied=0
[[ "$mode" != 1 ]] || { reserve=1048576; denied=1; }
lease="$(mktemp -d /tmp/sight-warp-contention.XXXXXX)"
trap 'rm -f "$lease/lll-gpu-init-v1.lock"; rmdir "$lease"' EXIT
extra=(LLL_GPU_INIT_LOCK_DIR="$lease" LLL_GPU_AUDIO_PRIORITY=0 LLL_GPU_ADAPTIVE_CADENCE=0 SIGHT_LONGPIPE_RESIDENT_CANVAS=0 SIGHT_LONGPIPE_KEEP_WARP_ON_GAP=0 SIGHT_LONGPIPE_WARP_LEASE_RETRY=0)
expected_checks=6
if [[ "$mode" == retry ]]; then
 c++ -std=c++20 -O2 -fPIC -shared "$DIAG_LEASE_PROBE" -ldl -o "$root/lease-probe.so"
 extra+=(LD_PRELOAD="$root/lease-probe.so" SIGHT_LONGPIPE_WARP_LEASE_RETRY=1 SIGHT_LONGPIPE_WARP_FALLBACK_TRACE=1 DIAG_EXPECT_ADMISSION=retry)
 expected_checks=7
elif [[ "${DIAG_CHECK_ADMISSION:-0}" == 1 ]]; then
 extra+=(DIAG_EXPECT_ADMISSION=zero)
 expected_checks=7
fi
set +e
timeout 50s xvfb-run -a -s '-screen 0 1440x900x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 LD_LIBRARY_PATH="$DIAG_SIGHT_RUNTIME" DIAG_ROOT="$root" DIAG_DENIED="$denied" SIGHT_ONNX_DEVICE=cuda SIGHT_LONGPIPE_CUDA_WARP=1 SIGHT_LONGPIPE_CUDA_WARP_RESERVE_MIB="$reserve" "${extra[@]}" "${launcher[@]}" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
grep -E 'WARPDIAG |WARPCOUNTS |CUDA session ready|Number of memory leaks:' "$root/obs.log" || true
echo "OBS_EXIT=$rc"
[[ "$rc" == 0 ]]
[[ $(grep -c 'WARPDIAG .*=[1]$' "$root/obs.log") == "$expected_checks" ]]
if [[ "$mode" == retry ]]; then
 [[ $(grep -c 'SIGHT_TEST_LEASE_COLLISION rc=-1 errno=11 released=1' "$root/obs.log") == 1 ]]
 [[ $(grep -c 'SIGHT_WARP_LEASE_RECOVERED .*retries=[1-8]' "$root/obs.log") == 1 ]]
fi
! grep -q 'WARPDIAG .*=[0]$' "$root/obs.log"
