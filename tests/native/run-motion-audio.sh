#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
root=$(mktemp -d /tmp/am-motion-audio.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
mkdir -p "$cfg/plugins/motion-audio-probe/bin/64bit"
printf '[General]\nFirstRun=true\nConfirmOnExit=false\n' >"$cfg/user.ini"
g++ -std=c++17 -fPIC -fvisibility=hidden -shared "$repo/tests/native/motion-audio-probe.cpp" "$repo/src/obs-audio.cpp" -o "$cfg/plugins/motion-audio-probe/bin/64bit/motion-audio-probe.so" $(pkg-config --cflags --libs Qt6Widgets) -I/usr/include/obs -lobs -lobs-frontend-api
set +e
timeout 25s xvfb-run -a -s '-screen 0 1600x1000x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
echo "OBS_EXIT=$rc"
grep MOTIONAUDIO "$root/obs.log" || true
[[ "$rc" == 0 ]]
[[ $(grep -c 'MOTIONAUDIO .*=[1]$' "$root/obs.log") == 11 ]]
! grep -q 'MOTIONAUDIO .*=[0]$' "$root/obs.log"
