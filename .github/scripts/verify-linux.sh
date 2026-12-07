#!/usr/bin/env bash
# Build against an explicit SDK; verify native tests and staged package.
# Never install into a user's OBS profile or upload a distributable.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
sdk="$(realpath "$1")"
work="$(realpath -m "$2")"
module="$3"
minimum_tests="$4"
engine="${OBS_CI_ENGINE_ROOT:?Set OBS_CI_ENGINE_ROOT to the pinned shared engine checkout}"
obsci="$engine/target/release/obs-ci"
test -x "$obsci"
archive_name="${ARCHIVE:-$module-linux-x86_64-obs32-test.tar.gz}"
case "${OBS_VERSION:-32.2.0}" in
  32.2.0)
    [[ "$archive_name" == "$module-linux-x86_64-obs32-test.tar.gz" || "$archive_name" == "$module-linux-x86_64-obs32.2.0-test.tar.gz" ]]
    layout=legacy; rel="bin/64bit/$module.so" ;;
  33.0.3)
    [[ "$module" == aftermarket && "$archive_name" == "$module-linux-x86_64-obs33.0.3-test.tar.gz" ]]
    layout=modern; rel="$module.so" ;;
  *) echo "Unsupported OBS version" >&2; exit 1 ;;
esac
mkdir -p "$work"
build="$work/build"
stage="$work/stage"
test ! -e "$stage"
test -s "$sdk/lib/cmake/libobs/libobsConfig.cmake"
test -s "$sdk/lib/cmake/obs-frontend-api/obs-frontend-apiConfig.cmake"
args=()
if [[ "$module" == aftermarket ]]; then args+=("-DAFTERMARKET_PACKAGE_LAYOUT=$layout"); fi
if [[ "$module" == obs-streaming-media ]]; then
  # OBS 32.2.0 records this obs-websocket gitlink. Source archives omit
  # submodule contents; fetch and verify the exact public API header.
  rev=1ef34bf48110c2a18184e50e41cd0b1a855e2147
  digest=c29e8e38ee66c36db79cae86217ab0f270aad39f97e82090809d087c281b7948
  mkdir -p "$work/headers"
  header="$work/headers/obs-websocket-api.h"
  curl -fsSL --retry 3 "https://raw.githubusercontent.com/obsproject/obs-websocket/$rev/lib/obs-websocket-api.h" -o "$header"
  printf '%s  %s\n' "$digest" "$header" | sha256sum -c -
  args+=("-DOBS_WEBSOCKET_INCLUDE_DIR=$work/headers" "-DSTREAMING_MEDIA_RUNTIME_DIR=")
elif [[ "$module" != aftermarket ]]; then
  echo "Unsupported pilot module: $module" >&2
  exit 2
fi
export PYTHONDONTWRITEBYTECODE=1
python3 "$root/.github/scripts/test-readme-links.py"
python3 "$root/.github/scripts/check_readme_links.py" "$root/README.md"
cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=ON "-Dlibobs_DIR=$sdk/lib/cmake/libobs" \
  "-Dobs-frontend-api_DIR=$sdk/lib/cmake/obs-frontend-api" "${args[@]}"
cmake --build "$build" --parallel 4
export LD_LIBRARY_PATH="$sdk/lib:$sdk/lib/obs-plugins${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export LIBGL_ALWAYS_SOFTWARE=1
xvfb-run -a python3 "$engine/scripts/native_ctest.py" run --build "$build" \
  --output "$work/ctest-evidence" --config Release --minimum-tests "$minimum_tests" --test-timeout 60
cp "$work/ctest-evidence/inventory.json" "$work/tests.json"
cp "$work/ctest-evidence/ctest.xml" "$work/ctest.xml"
cmake --install "$build" --prefix "$stage/$module"
binary="$stage/$module/$rel"
test -s "$binary"
# Exact payload allowlist: no configuration, source, bundled runtimes,
# or build outputs accidentally enter this preliminary plugin package.
expected=$(printf '%s\n' "$module/$rel")
if [[ "$module" == aftermarket ]]; then
  helper_rel="$(dirname "$rel")/aftermarket-restart-helper"
  helper_rel="${helper_rel#./}"
  helper="$stage/$module/$helper_rel"
  test -s "$helper" && test -x "$helper"
  expected=$(printf '%s\n' "$module/$rel" "$module/$helper_rel" "$module/data/LICENSE" "$module/data/THIRD_PARTY_NOTICES.txt")
  cmp "$root/LICENSE" "$stage/$module/data/LICENSE"
  cmp "$root/third_party/libebur128/THIRD_PARTY_NOTICES.txt" "$stage/$module/data/THIRD_PARTY_NOTICES.txt"
fi
test "$(find "$stage" -mindepth 1 ! -type d -printf '%P\n' | sort)" = "$(printf '%s\n' "$expected" | sort)"
if readelf -d "$binary" | grep -E '(RPATH|RUNPATH)' ; then
  echo "Unexpected embedded runtime search path" >&2
  exit 1
fi
ldd "$binary" > "$work/dependencies.txt"
if [[ "$module" == aftermarket ]]; then
  if readelf -d "$helper" | grep -E '(RPATH|RUNPATH)'; then
    echo "Unexpected restart helper runtime search path" >&2
    exit 1
  fi
  ldd "$helper" >> "$work/dependencies.txt"
fi
if grep -F "not found" "$work/dependencies.txt"; then exit 1; fi
test ! -e "$work/$archive_name" && test ! -e "$work/SHA256SUMS"
"$obsci" pack --stage "$stage" --output "$work/packed" --archive-name "$archive_name"
mv "$work/packed/$archive_name" "$work/packed/SHA256SUMS" "$work/"
rmdir "$work/packed"
tar -tzf "$work/$archive_name" > "$work/package-members.txt"
grep -Fx "$module/$rel" "$work/package-members.txt"
(cd "$work" && sha256sum -c SHA256SUMS)
mkdir "$work/extracted"
tar -xzf "$work/$archive_name" -C "$work/extracted"
test "$(find "$work/extracted" -mindepth 1 ! -type d -printf '%P\n' | sort)" = "$(printf '%s\n' "$expected" | sort)"
cmp "$binary" "$work/extracted/$module/$rel"
if [[ "$module" == aftermarket ]]; then
  test -x "$work/extracted/$module/$helper_rel"
  cmp "$helper" "$work/extracted/$module/$helper_rel"
  cmp "$root/LICENSE" "$work/extracted/$module/data/LICENSE"
  cmp "$root/third_party/libebur128/THIRD_PARTY_NOTICES.txt" "$work/extracted/$module/data/THIRD_PARTY_NOTICES.txt"
fi
echo "Native tests and local package validation passed; not a release."
