#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
module="$(realpath "${1:-$repo/build/aftermarket.so}")"
root=$(mktemp -d /tmp/am-filter-graph.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/aftermarket/bin/64bit" "$cfg/plugins/filter-graph-probe/bin/64bit" "$cfg/plugin_config/aftermarket"
cp "$module" "$cfg/plugins/aftermarket/bin/64bit/aftermarket.so"
printf '[General]\nFirstRun=true\n' >"$cfg/user.ini"
if [[ -n "${GRAPH_TEST_THEME:-}" ]]; then
  cp -a "$HOME/.config/obs-studio/themes" "$cfg/"
  printf '\n[Appearance]\nTheme=%s\nFontScale=10\nDensity=-2\n' "$GRAPH_TEST_THEME" >>"$cfg/user.ini"
fi
printf '{"enabled":true,"motion":false,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
g++ -std=c++17 -fPIC -shared "$repo/tests/native/filter-graph-probe.cpp" -o "$cfg/plugins/filter-graph-probe/bin/64bit/filter-graph-probe.so" $(pkg-config --cflags --libs Qt6Widgets) -I/usr/include/obs -lobs -lobs-frontend-api
if [[ "${2:-}" == "--native-window" ]]; then
  timeout 45s nice -n 10 xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 PRESET_ROOT="$root" PRESET_NATIVE_WINDOW=1 obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
  grep -E "GRAPHCHECK" "$root/obs.log"
  [[ $(grep -c 'GRAPHCHECK window_.*=1$' "$root/obs.log") == 21 ]]
  ! grep -q 'GRAPHCHECK .*=[0]$' "$root/obs.log"
  exit 0
fi
if [[ "${2:-}" == "--sidechain" || "${2:-}" == "--builder-sidechain" ]]; then
  phase=1; prefix=side; count=10
  if [[ "$2" == "--builder-sidechain" ]]; then phase=builder; prefix=builder_side; count=11; fi
  dsp="$(realpath "${3:?HyperDSP installed plugin directory required}")"
  mkdir -p "$cfg/plugins/hyperdsp/bin/64bit"
  cp "$dsp/bin/64bit/hyperdsp.so" "$cfg/plugins/hyperdsp/bin/64bit/"
  cp -a "$dsp/data" "$cfg/plugins/hyperdsp/data"
  timeout 60s nice -n 10 xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 PRESET_ROOT="$root" PRESET_SIDECHAIN="$phase" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
  grep -E "GRAPHCHECK|SIDE_RMS" "$root/obs.log"
  [[ $(grep -c "GRAPHCHECK ${prefix}_.*=1$" "$root/obs.log") == "$count" ]]
  ! grep -q 'GRAPHCHECK .*=[0]$' "$root/obs.log"
  exit 0
fi
if [[ "${2:-}" == "--aux" ]]; then
  hs="$(realpath "${3:?HyperShaderFX installed plugin directory required}")"
  mkdir -p "$cfg/plugins/hypershader/bin/64bit"
  cp "$hs/bin/64bit/hypershader.so" "$cfg/plugins/hypershader/bin/64bit/"
  cp -a "$hs/data" "$cfg/plugins/hypershader/data"
  timeout 45s nice -n 10 xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 PRESET_ROOT="$root" PRESET_AUX=1 obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
  grep -E "GRAPHCHECK" "$root/obs.log"
  [[ $(grep -c 'GRAPHCHECK aux_.*=1$' "$root/obs.log") == 12 ]]
  ! grep -q 'GRAPHCHECK .*=[0]$' "$root/obs.log"
  exit 0
fi
if [[ "${2:-}" == "--restart" ]]; then
  for phase in seed read; do
    timeout 45s nice -n 10 xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 PRESET_ROOT="$root" PRESET_RESTART="$phase" obs --multi --disable-shutdown-check --no-updater >"$root/obs-$phase.log" 2>&1
    grep -E "GRAPHCHECK" "$root/obs-$phase.log"
    ! grep -q 'GRAPHCHECK .*=[0]$' "$root/obs-$phase.log"
  done
  [[ $(grep -c 'GRAPHCHECK restart_seed_moved=1$' "$root/obs-seed.log") == 1 ]]
  [[ $(grep -c 'GRAPHCHECK restart_saved_.*=1$' "$root/obs-read.log") == 2 ]]
  exit 0
fi
set +e
timeout 100s nice -n 10 xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 PRESET_ROOT="$root" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
echo "OBS_EXIT=$rc"
grep -E "GRAPHCHECK" "$root/obs.log" || true
[[ "$rc" == 0 ]]
[[ $(grep -c 'GRAPHCHECK .*=[1]$' "$root/obs.log") == 82 ]]
! grep -q 'GRAPHCHECK .*=[0]$' "$root/obs.log"
