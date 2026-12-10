#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
module="$(realpath "${1:-$repo/build/aftermarket.so}")"
root=$(mktemp -d /tmp/am-tab-title.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/aftermarket/bin/64bit" "$cfg/plugins/tab-probe/bin/64bit" "$cfg/plugin_config/aftermarket"
cp "$module" "$cfg/plugins/aftermarket/bin/64bit/aftermarket.so"
printf '[General]\nFirstRun=true\nConfirmOnExit=false\n' >"$cfg/user.ini"
printf '{"enabled":true,"motion":true,"collapsiblePropertyGroups":true,"rules":[],"gradient":{"enabled":true,"titlebars":true,"titlebarFill":%s,"sliders":false,"progress":false,"pattern":"flow","period":1200,"colors":["#31748f","#c4a7e7"]}}\n' "${TAB_TITLE_FILL:-true}" >"$cfg/plugin_config/aftermarket/rules.json"
if [[ "${CURRENT_HEADER_STYLE:-0}" == 1 ]]; then
 python3 - "$cfg/plugin_config/aftermarket/rules.json" <<'PY2'
import json,sys
from pathlib import Path
p=Path(sys.argv[1]);d=json.loads(p.read_text())
d['gradient'].update(pattern='vortex',period=4000,scale=125,colors=[],titlebars=False,titlebarFill=True,titlebarStrength=300)
p.write_text(json.dumps(d))
PY2
fi
if [[ "${VISIBLE_DITHER_TEST:-0}" == 1 ]]; then
 python3 - "$cfg/plugin_config/aftermarket/rules.json" <<'PY3'
import json,sys
from pathlib import Path
p=Path(sys.argv[1]);d=json.loads(p.read_text());d['gradient'].update(pattern='aurora',period=4500,scale=150,colors=[],titlebars=False,titlebarFill=True,titlebarStrength=300,dither=True,ditherPixelSize=10,ditherPattern='bayer8',ditherColorStep=24)
p.write_text(json.dumps(d))
PY3
fi
if [[ -n "${SECTION_TEST_THEME:-}" ]]; then
 cp -a "$HOME/.config/obs-studio/themes" "$cfg/"
 printf '\n[Appearance]\nTheme=%s\nFontScale=10\nDensity=-2\n' "$SECTION_TEST_THEME" >>"$cfg/user.ini"
fi
g++ -std=c++17 -fPIC -shared "$repo/tests/native/tab-title-probe.cpp" -o "$cfg/plugins/tab-probe/bin/64bit/tab-probe.so" $(pkg-config --cflags --libs Qt6Widgets Qt6Test) -I/usr/include/obs -lobs -lobs-frontend-api
set +e
timeout 35s xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 PRESET_ROOT="$root" TAB_TITLE_FILL="${TAB_TITLE_FILL:-true}" TAB_INK_TEST="${TAB_INK_TEST:-0}" TAB_PRESSED_INK="${TAB_PRESSED_INK:-}" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
echo "OBS_EXIT=$rc"
grep -E "TABCHECK|TABDETAIL" "$root/obs.log" || true
[[ "$rc" == 0 ]]
expected=31
if [[ "${TAB_INK_TEST:-0}" == 1 ]]; then expected=32; fi
if [[ "${TAB_INK_TEST:-0}" == 1 && -n "${TAB_PRESSED_INK:-}" ]]; then expected=33; fi
[[ $(grep -c 'TABCHECK .*=[1]$' "$root/obs.log") == "$expected" ]]
! grep -q 'TABCHECK .*=[0]$' "$root/obs.log"
