#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
module="$(realpath "${1:-$repo/build/aftermarket.so}")"
root=$(mktemp -d /tmp/am-health-stats.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/aftermarket/bin/64bit" "$cfg/plugins/health-probe/bin/64bit" "$cfg/plugin_config/aftermarket"
cp "$module" "$cfg/plugins/aftermarket/bin/64bit/aftermarket.so"
cp -a "$HOME/.config/obs-studio/themes" "$cfg/"
printf '[General]\nFirstRun=true\nConfirmOnExit=false\n[Appearance]\nTheme=com.myrqyry.Colorway.FluffyDark\nFontScale=10\nDensity=-2\n' >"$cfg/user.ini"
printf '{"enabled":true,"motion":false,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
printf '[health]\nplacement=3\ndiskWarningGiB=1000\n' >"$cfg/plugin_config/aftermarket/health-stats.ini"
count=18
test_env=()
if [[ "${2:-}" == "--mic-guard" ]]; then
  count=9
  printf 'micWarnings=true\n' >>"$cfg/plugin_config/aftermarket/health-stats.ini"
  test_env=(AM_HEALTH_MIC=1)
fi
g++ -std=c++17 -fPIC -shared "$repo/tests/native/health-stats-probe.cpp" -o "$cfg/plugins/health-probe/bin/64bit/health-probe.so" $(pkg-config --cflags --libs Qt6Widgets) -I"$repo/src" -I/usr/include/obs -lobs -lobs-frontend-api
set +e
timeout 35s xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 PRESET_ROOT="$root" "${test_env[@]}" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
echo "OBS_EXIT=$rc"
grep -E 'HEALTHCHECK|HEALTHDETAIL' "$root/obs.log" || true
[[ "$rc" == 0 ]]
[[ $(grep -c 'HEALTHCHECK .*=[1]$' "$root/obs.log") == "$count" ]]
! grep -q 'HEALTHCHECK .*=[0]$' "$root/obs.log"
