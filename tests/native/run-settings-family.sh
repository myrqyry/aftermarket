#!/usr/bin/env bash
# Real native OBS settings navigation with all three freshly built modules.
# Use installed resource/dependency files for opening settings only; isolate plugin config.
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
am="$(realpath "${1:?Aftermarket module}")"; sight="$(realpath "${2:?Sight module}")"; sound="$(realpath "${3:?Sound module}")"
root=$(mktemp -d /tmp/am-settings-family.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
installed="${XDG_CONFIG_HOME:-$HOME/.config}/obs-studio/plugins"
mkdir -p "$cfg/plugins" "$cfg/plugin_config/aftermarket"
# Link the large immutable runtimes rather than copying hundreds of MB.
for name in aftermarket live-latent-lab-sight live-latent-lab-sound; do
  base="$cfg/plugins/$name"; mkdir -p "$base/bin/64bit"
  for f in "$installed/$name/bin/64bit/"*; do
    [[ "$(basename "$f")" == "$name.so" ]] || ln -s "$f" "$base/bin/64bit/$(basename "$f")"
  done
  [[ ! -d "$installed/$name/data" ]] || ln -s "$installed/$name/data" "$base/data"
done
cp "$am" "$cfg/plugins/aftermarket/bin/64bit/aftermarket.so"
cp "$sight" "$cfg/plugins/live-latent-lab-sight/bin/64bit/live-latent-lab-sight.so"
cp "$sound" "$cfg/plugins/live-latent-lab-sound/bin/64bit/live-latent-lab-sound.so"
# A build-tree Sight module lacks the installed $ORIGIN lookup. Add it
# only to the disposable copy instead of globally overriding system OBS
# plugins' dependency search paths with LD_LIBRARY_PATH.
patchelf --add-rpath '$ORIGIN' "$cfg/plugins/live-latent-lab-sight/bin/64bit/live-latent-lab-sight.so"
mkdir -p "$cfg/plugins/settings-family-probe/bin/64bit"
cp -a "$HOME/.config/obs-studio/themes" "$cfg/"
if [[ -n "${SETTINGS_TEST_COLORWAY_BASE:-}" ]]; then
  cp "$SETTINGS_TEST_COLORWAY_BASE" "$cfg/themes/Colorway.obt"
fi
if [[ -n "${SETTINGS_TEST_PLUGINARIUM:-}" ]]; then
  target="$cfg/plugins/pluginarium"
  mkdir -p "$target/bin/64bit"
  cp "$SETTINGS_TEST_PLUGINARIUM" "$target/bin/64bit/pluginarium.so"
  ln -s "$installed/pluginarium/data" "$target/data"
fi
printf '[General]\nFirstRun=true\nConfirmOnExit=false\n[Appearance]\nTheme=%s\nFontScale=10\nDensity=-2\n' "${SETTINGS_TEST_THEME:-com.myrqyry.Colorway.Neumorphic.Pokemon.Venusaur}" >"$cfg/user.ini"
printf '{"enabled":true,"motion":false,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
g++ -std=c++17 -fPIC -shared "$repo/tests/native/settings-family-probe.cpp" -o "$cfg/plugins/settings-family-probe/bin/64bit/settings-family-probe.so" $(pkg-config --cflags --libs Qt6Widgets Qt6Test) -I/usr/include/obs -lobs -lobs-frontend-api
set +e
timeout 35s xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 PRESET_ROOT="$root" SETTINGS_EXPECT_PLUGINARIUM="${SETTINGS_TEST_PLUGINARIUM:+1}" SETTINGS_SUBTAB_TEST="${SETTINGS_SUBTAB_TEST:-0}" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
echo "OBS_EXIT=$rc"
grep -E 'FAMILY_SETTINGS|FAMILY_DETAIL|Native plugin settings bridge registered|failed to load' "$root/obs.log" || true
[[ "$rc" == 0 ]]
expected=13
if [[ -n "${SETTINGS_TEST_PLUGINARIUM:-}" ]]; then expected=$((expected+2)); fi
if [[ "${SETTINGS_SUBTAB_TEST:-0}" == 1 ]]; then expected=$((expected+1)); fi
if [[ -n "${SETTINGS_HOVER_INK:-}" ]]; then expected=$((expected+1)); fi
[[ $(grep -c 'FAMILY_SETTINGS .*=[1]$' "$root/obs.log") == "$expected" ]]
! grep -q 'FAMILY_SETTINGS .*=[0]$' "$root/obs.log"
