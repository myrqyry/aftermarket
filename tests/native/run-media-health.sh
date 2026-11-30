#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
module="$(realpath "${1:-$repo/build/aftermarket.so}")"
media="$(realpath "${2:-$repo/../obs-streaming-media/build/obs-streaming-media.so}")"
root=$(mktemp -d /tmp/am-media-health.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/aftermarket/bin/64bit" "$cfg/plugins/obs-streaming-media/bin/64bit" "$cfg/plugins/media-health-probe/bin/64bit" "$cfg/plugin_config/aftermarket"
cp "$module" "$cfg/plugins/aftermarket/bin/64bit/aftermarket.so"
cp "$media" "$cfg/plugins/obs-streaming-media/bin/64bit/obs-streaming-media.so"
printf '[General]\nFirstRun=true\n' >"$cfg/user.ini"
printf '{"enabled":true,"motion":false,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
g++ -std=c++17 -fPIC -shared "$repo/tests/native/media-health-probe.cpp" -o "$cfg/plugins/media-health-probe/bin/64bit/media-health-probe.so" $(pkg-config --cflags --libs Qt6Widgets) -I/usr/include/obs -lobs -lobs-frontend-api
set +e
timeout 45s nice -n 10 xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
echo "OBS_EXIT=$rc"
grep -E "MEDIACHECK" "$root/obs.log" || true
[[ "$rc" == 0 ]]
[[ $(grep -c 'MEDIACHECK .*=[1]$' "$root/obs.log") == 7 ]]
! grep -q 'MEDIACHECK .*=[0]$' "$root/obs.log"
