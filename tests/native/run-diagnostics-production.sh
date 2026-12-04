#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/../.." && pwd)"
# Explicit local artifacts; never download models or copy the live OBS profile.
: "${DIAG_SIGHT_MODULE:?}" "${DIAG_SIGHT_DATA:?}" "${DIAG_HS_MODULE:?}" "${DIAG_HS_DATA:?}" "${DIAG_EMULENS_MODULE:?}" "${DIAG_EMULENS_DATA:?}"
: "${DIAG_FACE:?}" "${DIAG_FACE_MODEL:?}" "${DIAG_MP_RUNTIME:?}" "${DIAG_SHADER_REL:?}"
aftermarket="$(realpath "${1:-$repo/build/aftermarket.so}")"
renderloom="$(realpath "${2:?Renderloom module path required}")"
root=$(mktemp -d /tmp/am-diagnostics-production.XXXXXX)
echo "Evidence: $root"
cfg="$root/home/.config/obs-studio"
stage(){
 local name="$1" module="$2" data="${3:-}"
 mkdir -p "$cfg/plugins/$name/bin/64bit"
 cp "$module" "$cfg/plugins/$name/bin/64bit/$name.so"
 if [[ -n "$data" ]]; then ln -s "$(realpath "$data")" "$cfg/plugins/$name/data"; fi
}
stage aftermarket "$aftermarket"
stage renderloom "$renderloom"
stage live-latent-lab-sight "$DIAG_SIGHT_MODULE" "$DIAG_SIGHT_DATA"
stage hypershader "$DIAG_HS_MODULE"
# HyperShaderFX checks canonical shader paths against the module data
# root. Materialize the test shader there, not a symlink outside it.
hsdata="$cfg/plugins/hypershader/data"
mkdir -p "$hsdata/$(dirname "$DIAG_SHADER_REL")"
cp "$DIAG_HS_DATA/$DIAG_SHADER_REL" "$hsdata/$DIAG_SHADER_REL"
ln -s "$(realpath "$DIAG_HS_DATA/models")" "$hsdata/models"
for entry in "$DIAG_HS_DATA"/*; do
 case "$(basename "$entry")" in shaders|models) ;; *) ln -s "$(realpath "$entry")" "$hsdata/";; esac
done
stage emulens "$DIAG_EMULENS_MODULE" "$DIAG_EMULENS_DATA"
mkdir -p "$cfg/plugins/production-probe/bin/64bit" "$cfg/plugin_config/aftermarket"
printf '[General]\nFirstRun=true\nConfirmOnExit=false\n' >"$cfg/user.ini"
printf '{"enabled":true,"motion":false,"rules":[]}\n' >"$cfg/plugin_config/aftermarket/rules.json"
g++ -std=c++17 -fPIC -shared "$repo/tests/native/diagnostics-production-probe.cpp" -o "$cfg/plugins/production-probe/bin/64bit/production-probe.so" $(pkg-config --cflags --libs Qt6Widgets) -I/usr/local/include/obs -I/usr/include/obs -lobs -lobs-frontend-api
launcher=()
if [[ -n "${OBS_TEST_SYSTEM_PLUGIN_DIR:-}" ]]; then
 launcher=(bwrap --bind / / --ro-bind "$OBS_TEST_SYSTEM_PLUGIN_DIR" "${OBS_TEST_SYSTEM_PLUGIN_TARGET:-/usr/lib/x86_64-linux-gnu/obs-plugins}" --)
fi
set +e
timeout 40s xvfb-run -a -s '-screen 0 1440x900x24' env HOME="$root/home" XDG_CONFIG_HOME="$root/home/.config" XDG_CACHE_HOME="$root/home/.cache" XDG_DATA_HOME="$root/home/.local/share" LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2 DIAG_ROOT="$root" DIAG_SHADER="$cfg/plugins/hypershader/data/$DIAG_SHADER_REL" "${launcher[@]}" obs --multi --disable-shutdown-check --no-updater >"$root/obs.log" 2>&1
rc=$?
set -e
grep -E 'PRODDIAG |PRODCOUNTS |PRODDELTAS |PRODTEXTURE |First real face tracking output|Number of memory leaks:' "$root/obs.log" || true
echo "OBS_EXIT=$rc"
[[ "$rc" == 0 ]]
[[ $(grep -c 'PRODDIAG .*=[1]$' "$root/obs.log") == 11 ]]
! grep -q 'PRODDIAG .*=[0]$' "$root/obs.log"
grep -q 'First real face tracking output' "$root/obs.log"
