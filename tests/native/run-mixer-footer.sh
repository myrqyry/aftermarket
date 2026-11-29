#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
module="$(realpath "${1:-$repo/build/aftermarket.so}")"
root=$(mktemp -d /tmp/am-mixer-footer.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/aftermarket/bin/64bit" "$cfg/plugins/footer-probe/bin/64bit" "$cfg/plugin_config/aftermarket"
cp "$module" "$cfg/plugins/aftermarket/bin/64bit/aftermarket.so"
printf '[General]\nFirstRun=true\nConfirmOnExit=false\n' >"$cfg/user.ini"
printf '{"enabled":true,"mixerBackside":true,"gradient":{"knobs":true,"knobMeters":true},"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
printf '{"version":1,"knobs":true,"autoGrid":true}\n' >"$cfg/plugin_config/aftermarket/front-audio-controls.json"
printf '\n[BasicWindow]\nVerticalVolControl=false\n' >>"$cfg/user.ini"
if [[ -n "${SECTION_TEST_THEME:-}" ]]; then
 cp -a "$HOME/.config/obs-studio/themes" "$cfg/"
 printf '\n[Appearance]\nTheme=%s\nFontScale=10\nDensity=-2\n' "$SECTION_TEST_THEME" >>"$cfg/user.ini"
fi
g++ -std=c++17 -fPIC -shared "$repo/tests/native/mixer-footer-probe.cpp" -o "$cfg/plugins/footer-probe/bin/64bit/footer-probe.so" $(pkg-config --cflags --libs Qt6Widgets Qt6Test) -I/usr/include/obs -lobs -lobs-frontend-api
set +e
timeout 35s xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 PRESET_ROOT="$root" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
echo "OBS_EXIT=$rc"
grep -E "FOOTCHECK|FOOTDETAIL" "$root/obs.log" || true
[[ "$rc" == 0 ]]
[[ $(grep -c 'FOOTCHECK .*=[1]$' "$root/obs.log") == 10 ]]
! grep -q 'FOOTCHECK .*=[0]$' "$root/obs.log"
