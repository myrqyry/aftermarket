#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
module="$(realpath "${1:-$repo/build/aftermarket.so}")"
root=$(mktemp -d /tmp/am-mixer-scene-order.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/aftermarket/bin/64bit" "$cfg/plugins/mixer-scene-order-probe/bin/64bit" "$cfg/plugin_config/aftermarket"
cp "$module" "$cfg/plugins/aftermarket/bin/64bit/aftermarket.so"
printf '[General]\nFirstRun=true\n' >"$cfg/user.ini"
printf '{"enabled":true,"motion":false,"mixerBackside":true,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
printf '\n[BasicWindow]\nVerticalVolControl=false\n' >>"$cfg/user.ini"
printf '{"version":1,"knobs":false,"autoGrid":false,"channelOrder":[]}\n' >"$cfg/plugin_config/aftermarket/front-audio-controls.json"
g++ -std=c++17 -fPIC -shared "$repo/tests/native/mixer-scene-order-probe.cpp" -o "$cfg/plugins/mixer-scene-order-probe/bin/64bit/mixer-scene-order-probe.so" $(pkg-config --cflags --libs Qt6Widgets Qt6Test) -I/usr/include/obs -lobs -lobs-frontend-api
set +e
timeout 28s xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 PRESET_ROOT="$root" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
echo "OBS_EXIT=$rc"
grep -E "SCENEORDERCHECK" "$root/obs.log" || true
[[ "$rc" == 0 ]]
[[ $(grep -c 'SCENEORDERCHECK .*=[1]$' "$root/obs.log") == 8 ]]
! grep -q 'SCENEORDERCHECK .*=[0]$' "$root/obs.log"
