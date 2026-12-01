#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
module="$(realpath "${1:-$repo/build/aftermarket.so}")"
companion="$(realpath "${2:-$HOME/.config/obs-studio/plugins/atkaudio-pluginforobs}")"
test -f "$companion/bin/64bit/atkaudio-pluginforobs.so"
root=$(mktemp -d /tmp/am-atkaudio-native.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/aftermarket/bin/64bit" "$cfg/plugins/atkaudio-probe/bin/64bit" "$cfg/plugin_config/aftermarket"
cp "$module" "$cfg/plugins/aftermarket/bin/64bit/aftermarket.so"
cp -a "$companion" "$cfg/plugins/atkaudio-pluginforobs"
printf '[General]\nFirstRun=true\nConfirmOnExit=false\n' >"$cfg/user.ini"
printf '{"enabled":true,"motion":false,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
g++ -std=c++17 -fPIC -shared "$repo/tests/native/atkaudio-probe.cpp" -o "$cfg/plugins/atkaudio-probe/bin/64bit/atkaudio-probe.so" $(pkg-config --cflags --libs Qt6Widgets Qt6Test) -I/usr/include/obs -lobs -lobs-frontend-api
set +e
timeout 45s nice -n 10 xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
echo "OBS_EXIT=$rc"
grep -E 'ATKCHECK' "$root/obs.log" || true
[[ "$rc" == 0 ]]
[[ $(grep -c 'ATKCHECK .*=1$' "$root/obs.log") == 6 ]]
! grep -q 'ATKCHECK .*=0$' "$root/obs.log"
