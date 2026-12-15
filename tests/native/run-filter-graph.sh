#!/usr/bin/env bash
set -euo pipefail
if [[ "${GRAPH_RUNNER_FROZEN:-}" != 1 ]]; then
  repo="$(cd "$(dirname "$0")/../.." && pwd)"
  frozen=$(mktemp -d /tmp/am-graph-runner.XXXXXX)
  cp "$0" "$frozen/run.sh"
  cp "$repo/tests/native/filter-graph-probe.cpp" "$frozen/probe.cpp"
  exec env GRAPH_RUNNER_FROZEN=1 GRAPH_RUNNER_ROOT="$frozen" GRAPH_RUNNER_REPO="$repo" bash "$frozen/run.sh" "$@"
fi
repo="${GRAPH_RUNNER_REPO:?}"
[[ "$0" == "${GRAPH_RUNNER_ROOT:?}/run.sh" && "$GRAPH_RUNNER_ROOT" == /tmp/am-graph-runner.* ]]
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
g++ -std=c++17 -fPIC -shared "$GRAPH_RUNNER_ROOT/probe.cpp" -o "$cfg/plugins/filter-graph-probe/bin/64bit/filter-graph-probe.so" $(pkg-config --cflags --libs Qt6Widgets) -I/usr/include/obs -lobs -lobs-frontend-api
launch_obs() {
  local limit="$1" logfile="$2"; shift 2
  [[ "$root" == /tmp/am-filter-graph.* && "$cfg" == "$root/home/.config/obs-studio" ]] || return 98
  [[ -f "$cfg/plugins/filter-graph-probe/bin/64bit/filter-graph-probe.so" ]] || return 98
  timeout "$limit" nice -n 10 xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 PRESET_ROOT="$root" "$@" /usr/bin/obs --multi --disable-shutdown-check --no-updater >"$logfile" 2>&1
}
if [[ "${2:-}" == "--benchmark" ]]; then
  launch_obs 45s "$root/obs.log" PRESET_BENCHMARK=1
  grep -E 'GRAPHCHECK benchmark_|GRAPHBENCH' "$root/obs.log"
  [[ $(grep -c 'GRAPHCHECK benchmark_.*=1$' "$root/obs.log") == 2 ]]
  ! grep -q 'GRAPHCHECK .*=[0]$' "$root/obs.log"
  grep -q 'GRAPHBENCH samples=20 ' "$root/obs.log"
  exit 0
fi
if [[ "${2:-}" == "--source-tabs" ]]; then
  printf '{"enabled":true,"motion":false,"unifiedSourceEditor":true,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
  launch_obs 45s "$root/obs.log" PRESET_SOURCE_TABS=1
  grep -E 'GRAPHCHECK tabs_' "$root/obs.log"
  [[ $(grep -c 'GRAPHCHECK tabs_.*=1$' "$root/obs.log") == 8 ]]
  ! grep -q 'GRAPHCHECK .*=[0]$' "$root/obs.log"
  exit 0
fi
if [[ "${2:-}" == "--native-window" ]]; then
  launch_obs 65s "$root/obs.log" PRESET_NATIVE_WINDOW=1
  grep -E "GRAPHCHECK" "$root/obs.log"
  [[ $(grep -c 'GRAPHCHECK window_.*=1$' "$root/obs.log") == 88 ]]
  ! grep -q 'GRAPHCHECK .*=[0]$' "$root/obs.log"
  exit 0
fi
if [[ "${2:-}" == "--sidechain" || "${2:-}" == "--builder-sidechain" ]]; then
  phase=1; prefix=side; count=12
  if [[ "$2" == "--builder-sidechain" ]]; then phase=builder; prefix=builder_side; count=13; fi
  dsp="$(realpath "${3:?HyperDSP installed plugin directory required}")"
  mkdir -p "$cfg/plugins/hyperdsp/bin/64bit"
  cp "$dsp/bin/64bit/hyperdsp.so" "$cfg/plugins/hyperdsp/bin/64bit/"
  cp -a "$dsp/data" "$cfg/plugins/hyperdsp/data"
  launch_obs 60s "$root/obs.log" PRESET_SIDECHAIN="$phase"
  grep -E "GRAPHCHECK|SIDE_RMS" "$root/obs.log"
  [[ $(grep -c "GRAPHCHECK ${prefix}_.*=1$" "$root/obs.log") == "$count" ]]
  ! grep -q 'GRAPHCHECK .*=[0]$' "$root/obs.log"
  exit 0
fi
if [[ "${2:-}" == "--modulation" ]]; then
  dsp="$(realpath "${3:?HyperDSP plugin directory required}")"
  framerot="$(realpath "${4:?Framerot module required}")"
  mkdir -p "$cfg/plugins/hyperdsp/bin/64bit" "$cfg/plugins/framerot/bin/64bit"
  cp "$dsp/bin/64bit/hyperdsp.so" "$cfg/plugins/hyperdsp/bin/64bit/"
  cp -a "$dsp/data" "$cfg/plugins/hyperdsp/data"
  cp "$framerot" "$cfg/plugins/framerot/bin/64bit/framerot.so"
  launch_obs 65s "$root/obs.log" PRESET_MODULATION=1
  grep -E 'GRAPHCHECK mod_' "$root/obs.log"
  [[ $(grep -c 'GRAPHCHECK mod_.*=1$' "$root/obs.log") == 8 ]]
  ! grep -q 'GRAPHCHECK .*=[0]$' "$root/obs.log"
  exit 0
fi
if [[ "${2:-}" == "--aux" ]]; then
  hs="$(realpath "${3:?HyperShaderFX installed plugin directory required}")"
  mkdir -p "$cfg/plugins/hypershader/bin/64bit"
  cp "$hs/bin/64bit/hypershader.so" "$cfg/plugins/hypershader/bin/64bit/"
  cp -a "$hs/data" "$cfg/plugins/hypershader/data"
  launch_obs 45s "$root/obs.log" PRESET_AUX=1
  grep -E "GRAPHCHECK" "$root/obs.log"
  [[ $(grep -c 'GRAPHCHECK aux_.*=1$' "$root/obs.log") == 14 ]]
  ! grep -q 'GRAPHCHECK .*=[0]$' "$root/obs.log"
  exit 0
fi
if [[ "${2:-}" == "--restart" ]]; then
  for phase in seed read; do
    launch_obs 45s "$root/obs-$phase.log" PRESET_RESTART="$phase"
    grep -E "GRAPHCHECK" "$root/obs-$phase.log"
    ! grep -q 'GRAPHCHECK .*=[0]$' "$root/obs-$phase.log"
  done
  [[ $(grep -c 'GRAPHCHECK restart_seed_moved=1$' "$root/obs-seed.log") == 1 ]]
  [[ $(grep -c 'GRAPHCHECK restart_saved_.*=1$' "$root/obs-read.log") == 2 ]]
  exit 0
fi
set +e
launch_obs 100s "$root/obs.log"
rc=$?
set -e
echo "OBS_EXIT=$rc"
grep -E "GRAPHCHECK" "$root/obs.log" || true
[[ "$rc" == 0 ]]
[[ $(grep -c 'GRAPHCHECK .*=[1]$' "$root/obs.log") == 113 ]]
! grep -q 'GRAPHCHECK .*=[0]$' "$root/obs.log"
