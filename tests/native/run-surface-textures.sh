#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
theme_repo="${COLORWAY_REPO:-$HOME/loam/colorway}"
module="$(realpath "${1:-$repo/build/aftermarket.so}")"
root=$(mktemp -d /tmp/am-surface-native.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/aftermarket/bin/64bit" "$cfg/plugins/texture-probe/bin/64bit" "$cfg/plugin_config/aftermarket" "$cfg/themes" "$root/obs-data/themes"
cp "$module" "$cfg/plugins/aftermarket/bin/64bit/aftermarket.so"
cp "$theme_repo/themes/Colorway.obt" "$theme_repo/themes/Colorway-90sAnime.ovt" "$cfg/themes/"
cp -a "$theme_repo/icons" "$theme_repo/patterns" "$cfg/themes/"
(cd "$theme_repo" && node scripts/neumorphic-base.mjs --output "$root/generated" >/dev/null)
cp "$root/generated/Colorway-Neumorphic.obt" "$root/generated/Colorway-Neumorphic-90sAnime.ovt" "$cfg/themes/"
printf '[General]\nFirstRun=true\nConfirmOnExit=false\n[Appearance]\nTheme=com.myrqyry.Colorway.Neumorphic.90sAnime\nFontScale=10\nDensity=-2\n' >"$cfg/user.ini"
printf '{"enabled":true,"motion":false,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
g++ -std=c++17 -fPIC -shared "$repo/tests/native/surface-textures-probe.cpp" -o "$cfg/plugins/texture-probe/bin/64bit/texture-probe.so" $(pkg-config --cflags --libs Qt6Widgets) -I/usr/include/obs -lobs -lobs-frontend-api
ulimit -c 0
set +e
timeout -k 5s 40s xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" OBS_DATA_PATH="$root/obs-data/" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 PRESET_ROOT="$root" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
echo "OBS_EXIT=$rc"
grep -E 'TEXTURECHECK|TEXTUREDETAIL' "$root/obs.log" || true
[[ "$rc" == 0 ]]
[[ $(grep -c 'TEXTURECHECK .*=[1]$' "$root/obs.log") == 7 ]]
! grep -q 'TEXTURECHECK .*=[0]$' "$root/obs.log"
