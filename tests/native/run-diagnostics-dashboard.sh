#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
module="$(realpath "${1:-$repo/build/aftermarket.so}")"
renderloom="$(realpath "${2:?Renderloom module path required}")"
root=$(mktemp -d /tmp/am-diagnostics-dashboard.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/aftermarket/bin/64bit" "$cfg/plugins/renderloom/bin/64bit" "$cfg/plugins/diagnostics-probe/bin/64bit" "$cfg/plugin_config/aftermarket"
cp "$module" "$cfg/plugins/aftermarket/bin/64bit/aftermarket.so"
cp "$renderloom" "$cfg/plugins/renderloom/bin/64bit/renderloom.so"
printf '12:00:01.001: NVENC error: PRIVATE_HISTORY_LOG\n' > "$root/PRIVATE_HISTORY_LOG.txt"
cat > "$root/PRIVATE_HISTORY_CRASH.txt" <<'CRASH_FIXTURE'
Unhandled exception: c0000005
Fault address: 123ABC (C:\PRIVATE_HISTORY_USER\obs-browser.dll)
libobs version: 33.0.1 (64-bit)
Thread ABC: PRIVATE_HISTORY_THREAD (Crashed)
Stack EIP Arg0 Arg1 Arg2 Arg3 Address
0001 0002 0003 0004 0005 0006 obs-browser.dll!PRIVATE_HISTORY_FUNCTION
CRASH_FIXTURE
ffmpeg -nostdin -hide_banner -loglevel error -f lavfi -i color=c=blue:s=160x90:r=25 \
    -f lavfi -i sine=frequency=440:sample_rate=48000 -t 1 -threads 1 \
    -c:v libx264 -pix_fmt yuv420p -c:a aac "$root/PRIVATE_HISTORY_MEDIA.mkv"

printf '[General]\nFirstRun=true\nConfirmOnExit=false\n' >"$cfg/user.ini"
printf '{"enabled":true,"motion":false,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
g++ -std=c++17 -fPIC -shared "$repo/tests/native/diagnostics-dashboard-probe.cpp" -o "$cfg/plugins/diagnostics-probe/bin/64bit/diagnostics-probe.so" $(pkg-config --cflags --libs Qt6Widgets) -I/usr/local/include/obs -I/usr/include/obs -lobs -lobs-frontend-api
launcher=()
if [[ -n "${OBS_TEST_SYSTEM_PLUGIN_DIR:-}" ]]; then
 launcher=(bwrap --bind / / --ro-bind "$OBS_TEST_SYSTEM_PLUGIN_DIR" "${OBS_TEST_SYSTEM_PLUGIN_TARGET:-/usr/lib/x86_64-linux-gnu/obs-plugins}" --)
fi
set +e
timeout 35s xvfb-run -a -s '-screen 0 1440x900x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 DIAG_ROOT="$root" "${launcher[@]}" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
grep 'DIAGCHECK ' "$root/obs.log" || true
echo "OBS_EXIT=$rc"
[[ "$rc" == 0 ]]
[[ $(grep -c 'DIAGCHECK .*=[1]$' "$root/obs.log") == 16 ]]
! grep -q 'DIAGCHECK .*=[0]$' "$root/obs.log"
