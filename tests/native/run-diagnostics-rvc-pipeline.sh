#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
: "${DIAG_SOUND_MODULE:?}" "${DIAG_SOUND_DATA:?}" "${DIAG_RVC_HELPER:?}" "${DIAG_RVC_MODEL:?}"
if [[ -z "${DIAG_RVC_STREAMING:-}" ]]; then : "${DIAG_RVC_LIBRARY:?}"; fi
root=$(mktemp -d /tmp/am-diagnostics-rvc.XXXXXX); echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
stage(){ local name="$1" module="$2" data="${3:-}"; mkdir -p "$cfg/plugins/$name/bin/64bit"; cp "$module" "$cfg/plugins/$name/bin/64bit/$name.so"; if [[ -n "$data" ]]; then ln -s "$(realpath "$data")" "$cfg/plugins/$name/data"; fi; }
stage aftermarket "${1:-$repo/build/aftermarket.so}"
stage live-latent-lab-sound "$DIAG_SOUND_MODULE" "$DIAG_SOUND_DATA"
mkdir -p "$cfg/plugins/rvc-diag-probe/bin/64bit" "$cfg/plugin_config/aftermarket" "$root/lease"
chmod 700 "$root/lease"
printf '[General]\nFirstRun=true\nConfirmOnExit=false\n' >"$cfg/user.ini"
printf '{"enabled":true,"motion":false,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
g++ -std=c++17 -pthread -fPIC -shared "$repo/tests/native/diagnostics-rvc-pipeline-probe.cpp" -o "$cfg/plugins/rvc-diag-probe/bin/64bit/rvc-diag-probe.so" $(pkg-config --cflags --libs Qt6Widgets) -I/usr/local/include/obs -I/usr/include/obs -lobs -lobs-frontend-api
set +e
timeout 50s xvfb-run -a -s '-screen 0 1440x900x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 DIAG_ROOT="$root" LLL_GPU_INIT_LOCK_DIR="$root/lease" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?;set -e
grep -E 'RVCDIAG |transport fault|Number of memory leaks:' "$root/obs.log" || true
echo "OBS_EXIT=$rc"
[[ "$rc" == 0 && $(grep -c 'RVCDIAG .*=[1]$' "$root/obs.log") == 10 ]]
! grep -q 'RVCDIAG .*=[0]$' "$root/obs.log"
