#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
module="$(realpath "${1:-$repo/build/aftermarket.so}")"
root=$(mktemp -d /tmp/am-routing-history.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/aftermarket/bin/64bit" "$cfg/plugins/routing-history-probe/bin/64bit" "$cfg/plugin_config/aftermarket"
cp "$module" "$cfg/plugins/aftermarket/bin/64bit/aftermarket.so"
count=20
device_env=()
if [[ "${2:-}" == "--front-refresh" ]]; then
  count=10
  device_env=(AM_FRONT_REFRESH=1)
elif [[ -n "${2:-}" ]]; then
  cp -a "$(realpath "$2")" "$cfg/plugins/audio-monitor"
  count=31
  device_env=(AM_DEVICE_TEST=1 "PULSE_SERVER=unix:/run/user/$(id -u)/pulse/native")
fi
printf '[General]\nFirstRun=true\n' >"$cfg/user.ini"
printf '{"enabled":true,"motion":false,"mixerBackside":true,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
g++ -std=c++17 -fPIC -shared "$repo/tests/native/routing-history-probe.cpp" -o "$cfg/plugins/routing-history-probe/bin/64bit/routing-history-probe.so" $(pkg-config --cflags --libs Qt6Widgets) -I/usr/include/obs -lobs -lobs-frontend-api
set +e
timeout 50s nice -n 10 xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 PRESET_ROOT="$root" "${device_env[@]}" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
echo "OBS_EXIT=$rc"
grep -E "ROUTECHECK|ROUTEDETAIL" "$root/obs.log" || true
[[ "$rc" == 0 ]]
[[ $(grep -c 'ROUTECHECK .*=[1]$' "$root/obs.log") == "$count" ]]
! grep -q 'ROUTECHECK .*=[0]$' "$root/obs.log"
