#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
module="$(realpath "${1:-$repo/build/aftermarket.so}")"
hyper="$(realpath "${2:-$HOME/.config/obs-studio/plugins/hyperdsp/bin/64bit/hyperdsp.so}")"
root=$(mktemp -d /tmp/am-midi-native.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/aftermarket/bin/64bit" "$cfg/plugins/hyperdsp/bin/64bit" "$cfg/plugins/midi-control-probe/bin/64bit" "$cfg/plugin_config/aftermarket"
cp "$module" "$cfg/plugins/aftermarket/bin/64bit/aftermarket.so"
cp "$hyper" "$cfg/plugins/hyperdsp/bin/64bit/hyperdsp.so"
printf '[General]\nFirstRun=true\n' >"$cfg/user.ini"
printf '{"enabled":true,"motion":false,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
g++ -std=c++17 -fPIC -shared "$repo/tests/native/midi-control-probe.cpp" -o "$cfg/plugins/midi-control-probe/bin/64bit/midi-control-probe.so" $(pkg-config --cflags --libs Qt6Widgets alsa) -I/usr/local/include/obs -lobs -lobs-frontend-api
set +e
timeout 35s nice -n 10 xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
echo "OBS_EXIT=$rc"
grep 'MIDICHECK' "$root/obs.log" || true
[[ "$rc" == 0 ]]
[[ $(grep -c 'MIDICHECK .*=[1]$' "$root/obs.log") == 28 ]]
! grep -q 'MIDICHECK .*=[0]$' "$root/obs.log"

python3 - "$cfg/plugin_config/aftermarket" <<'PYJSON'
import json,sys,pathlib
files=list(pathlib.Path(sys.argv[1]).glob("midi-*.json"))
assert len(files)==1, files
saved=json.loads(files[0].read_text())
assert saved["enabled"] and saved["instrument"]
assert {(m["kind"],m["number"],m["target"]) for m in saved["mappings"]}=={(1,7,1),(0,40,2),(0,41,0)}
print("MIDI_PERSISTENCE_PASS")
PYJSON
