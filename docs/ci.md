# CI and package verification

## Current qualification contract

The full shared matrix uses pinned workflow and engine `47121f8857ca9eab8db5e9476fc0821f98cfeb73` with
caller preflight, four engine builds, and verified Linux SDK-only caching.
Both Linux legs retain the specialized verifier and 50-test minimum.
The package allowlist requires the module, its adjacent restart helper,
GPL license and libebur128 notices (plus bundle metadata on macOS).
Linux verifies both executables' dependencies, rejects embedded runtime
search paths, and compares their extracted bytes and helper execute mode.
Native Windows/macOS fixtures reject missing helpers, unexpected files,
and missing licenses. Hosted runtime execution of the helper is not
established by these fixtures. The following sections record the earlier
pilot history.

## December 15 hosted and local checkpoint

[Shared run 49093383720](https://github.com/myrqyry/aftermarket/actions/runs/49093383720)
at 51bbe6f passed all four engine builds and all eight native targets.
[Run 49517356517](https://github.com/myrqyry/aftermarket/actions/runs/49517356517)
at 6815779 failed in the macOS ARM64 engine job's setup: the runner could
not parse the downloaded pinned actions/checkout action manifest.
The other three engine jobs passed; the native matrix was skipped.
No application compilation or test failure was observed in that run.
The workflow pin and test requirements remain unchanged.

The local configured build at 6815779 was current (Ninja had no work
to do). All 61 CTests passed in 50.15 seconds, with no failures or skips,
under isolated Xvfb and software OpenGL. The local SDK metadata reports
32.0.1 and the installed OBS runtime reports 32.2.0, with Qt 6.4.2.
This is not a new pinned hosted SDK build. The exact four-file legacy
stage passed notice byte comparisons, restart helper executable-mode,
shared-library and runtime-search-path checks, and archive readback.
The three native caller fixture tests against the pinned engine scripts,
the exact source-export test and maintained relative-link checks passed.
The local archive check uses Python tar readback, not a rebuilt shared
Rust packer. The staged module passed all 88 native Filters graph checks
again using the isolated default-theme X11 fixture; two unattributed
libobs shutdown leaks were reported. The 113 Inspector checks are
from the earlier same-code checkpoint, not this rerun. No live profile,
installation or release was changed.

## Local graph, native dialogs and Studio layouts — December 14–15, 2026

The following results are scoped to the indicated local source checkpoints,
using OBS 32.2.0 / Qt 6.4.2 on Linux X11 with disposable profiles and
software rendering. They are not claims of a new hosted matrix pass.

| Checkpoint | Qualification |
| --- | --- |
| `fc2603e` | 61/61 CTests, 88/88 native Filters checks, 113/113 Source Inspector checks; compact circular controls, painted contrast, preview suspend/resume, low-zoom placement and wiring, native settings/history |
| `af1309e` | 8/8 source-editor tab checks, including dirty Cancel/Save, same-source return and preservation of another source's editor |
| `9a5a222` | 21/21 native source section checks, including stable column positions after a real settings-driven native reload |
| `28b0716` | 24/24 native dock layout fidelity checks, including Preview-first PiP, Program pixels, inset drag and original widget restoration |
| `7fbf263` / `914054d` | 8/8 real HyperDSP-to-Framerot modulation checks; UUID-bound producer, effective signal, undo/redo, stale-provider refusal |

Run the current probes against a matching built module:

```sh
cmake --build build
ctest --test-dir build --output-on-failure
module=build/aftermarket.so
# Optional: set GRAPH_TEST_THEME to an installed theme ID.
tests/native/run-filter-graph.sh "$module" --native-window
tests/native/run-filter-graph.sh "$module"
tests/native/run-filter-graph.sh "$module" --source-tabs
tests/native/run-section-layout.sh "$module"
tests/native/run-section-layout.sh "$module" --filters
tests/native/run-dock-layout-fidelity.sh "$module"
# Optional: matching HyperDSP installation and UUID-aware Framerot module.
tests/native/run-filter-graph.sh "$module" --modulation \
  /path/to/hyperdsp /path/to/framerot.so
```

The native graph uses the existing OBS preview display, not a frame-readback
monitor; the separate Inspector capture is bounded and idle-output-only.
The preview hides during navigation and resumes after a quiet interval.
Native display tests qualify X11 only; active streaming, Wayland,
Windows/macOS, hardware performance and full process-restart endpoint
placement are not independently qualified. Two unattributed libobs
shutdown leaks were reported in the graph fixtures. PiP animation
intermediate geometry is tested in a Qt fixture; the native PiP probe
uses motion disabled. The graph screenshot gallery uses synthetic sources.

## Native filter graph qualification — 2026-12-03

The [December 3 hosted run](https://github.com/myrqyry/aftermarket/actions/runs/47220549949)
at `6a91b82` completed successfully: all four shared engine jobs and
all eight OBS 32.2.0/33.0.3 platform/SDK jobs passed. This is not hosted
qualification of the later native-dialog adapter.

Local Linux/X11 OBS 32.2.0 / Qt 6.4.2 checkpoint `ec6b4d5`:

| Gate | Result |
| --- | --- |
| CTest | 55/55 |
| Actual native Filters List/Graph switching and editing | 15/15 |
| Existing Source Inspector graph | 81/81 |
| Native property presets | 41/41 |

Earlier graph adapters passed isolated native HyperShaderFX texture
(12/12), standalone HyperDSP sidechain (10/10) and Effect Builder
(11/11) checks. These exercised actual rendered pixels and audio PCM;
they are not hardware-GPU or all-platform acceptance. The latest
native-window module was staged and installed with exact byte comparison
and dependency checks. A first staged run crashed in a libobs worker
before the switch; the root cause is unresolved, and the retry passed.
An earlier property widget lifetime crash was diagnosed and fixed.
Live-session and dedicated emergency-restore checks remain separate.

To reproduce on Linux from a matching SDK build, with OBS/Xvfb available:

```sh
cmake --build build
ctest --test-dir build --output-on-failure
stage=$(mktemp -d)
cmake --install build --prefix "$stage"
module="$stage/bin/64bit/aftermarket.so"
tests/native/run-filter-graph.sh "$module" --native-window
tests/native/run-filter-graph.sh "$module"
tests/native/run-property-presets.sh "$module"
# Optional companion integrations (use actual installed plugin directories):
tests/native/run-filter-graph.sh "$module" --aux "$HOME/.config/obs-studio/plugins/hypershader"
tests/native/run-filter-graph.sh "$module" --sidechain "$HOME/.config/obs-studio/plugins/hyperdsp"
tests/native/run-filter-graph.sh "$module" --builder-sidechain "$HOME/.config/obs-studio/plugins/hyperdsp"
tests/native/run-filter-graph.sh "$module" --restart
```

The probes use disposable profiles and do not edit the user's active scene
collection. Run native GUI checks separately from hosted compile/package
checks. The workflow minimum is 50 CTests; every registered test
must pass.

## Later local graph and diagnostics checkpoints

These historical local receipts are separate from hosted run `47220549949`;
see the December 15 checkpoint for later revision-specific matrix evidence.

| Source checkpoint | Local Linux OBS 32.2.0 / Qt 6.4.2 result |
| --- | --- |
| `622730a` rounded nodes, typed sockets and palette contrast | 21/21 native-window dark and light checks, staged 21/21; existing graph 82/82; CTest 55/55 |
| `038e453` title drag and searchable picker | 26/26 native-window checks, staged 26/26; existing graph 82/82; CTest 55/55 |
| `00ab46f` minimap and persistent node accents | Staged 38/38 in each dark and Colorway light; existing graph 82/82; CTest 55/55 |
| `53ab6f8` native diagnostics dashboard | CTest 57/57; native dashboard 11/11 with actual Renderloom and a Sight counter fixture |
| `0f62f04` simultaneous production producers | 10/10 native checks with actual Renderloom, Sight, HyperShaderFX and EmuLensFX |
| `966d8d6` optional owned texture byte gauge | CTest 57/57; simultaneous production probe 11/11, including a 2.1 MiB logical EmuLensFX gauge |

The production telemetry runs used isolated software OpenGL, actual local
modules and models, and reported zero libobs leaks at exit. They establish
the telemetry path, not physical-GPU performance or streaming overhead.
The graph's companion integration checks were not repeated at every later
checkpoint. See the repository development history and the
[diagnostics guide](user-guide.md#plugin-diagnostics) for scope and limits.

To run the native diagnostics probes with matching local builds:

```sh
tests/native/run-diagnostics-dashboard.sh build/aftermarket.so /path/to/renderloom.so
# Requires explicit DIAG_* module/data/model/fixture paths (see script).
tests/native/run-diagnostics-production.sh build/aftermarket.so /path/to/renderloom.so
```

The production runner requires `DIAG_SIGHT_MODULE`, `DIAG_SIGHT_DATA`,
`DIAG_HS_MODULE`, `DIAG_HS_DATA`, `DIAG_EMULENS_MODULE`,
`DIAG_EMULENS_DATA`, `DIAG_FACE`, `DIAG_FACE_MODEL`,
`DIAG_MP_RUNTIME` and `DIAG_SHADER_REL`. It uses local inputs without
downloading models or copying the active OBS profile.

## Original pilot

The initial Linux CI pilot adapts the pinned OBS SDK build from Framerot
(commit 16d1ece8), the strict test gate and version-specific build approach
from Timeline, and the package/content integrity checks from both.
The two pilot repositories carry self-contained copies so neither needs
access to another private repository at build time. Promote a shared,
versioned workflow only after the pilots qualify.

## Verification stages

1. Check common relative Markdown links and HTML image sources in README.
   These checks do not validate remote URLs or heading anchors.
2. Download OBS 32.2.0 source and verify its pinned SHA-256 before
   building and installing the SDK into runner-local storage.
3. Configure a clean Release build with explicit SDK CMake package paths.
4. Require the native CTest suite to register at least the baseline number
   of tests and pass under Xvfb/software rendering without skipped tests.
5. Stage the module via CMake install, enforce the exact plugin module and
   required third-party notice payload, reject embedded runtime search paths,
   and check shared libraries.
6. Create a temporary archive, verify its SHA-256, extract it separately,
   and compare the extracted module and notice against their expected contents.

The original pilot ran on pull requests, pushes to main/master, and manual
dispatch without automatic release or binary upload. Current shared CI
uploads verified test packages with read-only repository permissions. The checksum is recorded in the run summary.
A passing job establishes the tested Linux SDK/build/package path, not
interactive OBS behavior, GPU-driver coverage, or cross-platform support.
No user OBS profile is modified by the verifier.

## Reproduce on a developer machine

Run from the project root with build dependencies installed. For the
exact CI SDK, use an empty temporary directory and run:

    bash .github/scripts/prepare-obs32-sdk.sh /tmp/plugin-obs32-sdk

Then run the project-specific verifier (see the workflow for the module
name and baseline test count) against /tmp/plugin-obs32-sdk/sdk and a
new empty work directory. You may instead pass a matching local SDK prefix
such as /usr/local; that result qualifies the installed local SDK only.
Keep the live OBS application and profile separate from build staging.

## Local qualification — 2026-11-24

The pinned OBS 32.2.0 SDK was downloaded, checksum-verified and built
from source. A clean Release build of the committed source plus this
CI change passed all 32 CTest cases, the module-only package allowlist,
shared-library checks, SHA-256 verification and extraction comparison.
The original 32-test SDK/package qualification above is historical, not a
claim that the latest package was requalified against that SDK.

## Historical qualification — 2026-11-25

The local build at `f111fbe` passed all **44/44 CTests** using the installed
OBS 32.2.0 SDK and Qt 6.4.2. The CI minimum now follows the expanded
46-test baseline; the gate runs every registered test and rejects skipped
or failing tests.

The latest completed hosted run before this documentation refresh,
[45740037866](https://github.com/myrqyry/aftermarket/actions/runs/45740037866)
at `58df432`, successfully prepared the pinned SDK and built the module,
but failed two of 44 tests:

- `command-center`: line 31, launcher visibility assertion.
- `menu-augmentation`: line 363, popup anchor-distance assertion.

The package/checksum stages did not complete. Neither test is waived.
The launcher test reproduced the same assertion locally with Qt font DPI 72:
its fixture had not guaranteed the 20px minimum menu-bar height. It now
provides a suitable height and explicitly checks hiding and restoring the
launcher on short menu bars, including a separate 72-DPI CTest case. The popup test runs on Qt XCB inside a dedicated
1280x1024 Xvfb display (requires `xvfb` and `xauth`), rather than forcing
Qt offscreen, and checks anchoring against the actual space on each side.
Other offscreen widget tests keep their existing backend.
A local Release verification of the CI fix on the `1011155` baseline
passed all 45 CTests, the installed local SDK dependency checks, and the
module-only archive checksum/extraction checks. This was not a hosted
verification or a release.
Hosted run [45762058216](https://github.com/myrqyry/aftermarket/actions/runs/45762058216)
passed at `2a56611` (45 tests, before loudness integration). The combined
loudness package has a separate 46-test qualification baseline and requires
the bundled libebur128 notice at `aftermarket/data/THIRD_PARTY_NOTICES.txt`.
Local Release verification against the installed SDK passed all 46 CTests
and both staged/extracted file checks, including the notice. Its hosted
qualification is separate.
A new push to main/master triggers the existing workflow, not a release.

Run local relative-link checks for the maintained documentation with:

    python3 .github/scripts/test-readme-links.py
    for doc in README.md docs/*.md .meristem/PROJECT.md ACTIVE_WORK.md; do
      python3 .github/scripts/check_readme_links.py "$doc"
    done

These checks cover relative file targets, not remote sites or every
heading anchor.

The temporary archives are intentionally not release packages. Public
redistribution requires the owner to establish licensing, provenance and
platform qualification first. Never publish local logs, scenes, models,
private development notes, or third-party executables by default.

## Shared CI pilot

The shared reusable workflow is pinned to candidate revision 238f06a,
derived from the hosted-qualified EmuLens workflow. Linux OBS 32.2.0
still requires all 46 CTests and the
exact module/third-party notice extraction check, and now uses the
common versioned archive and handoff gate. At the time of this pilot, source-package upload was disabled and the
repository did not yet carry a project-level license.
Windows, macOS and OBS33 require separate native qualification.
Binary test artifacts are uploaded for download. Aftermarket now uses
GPL-3.0-or-later; use the exact source commit identified by the CI run
for the corresponding source. All staged packages include the GPL text
and the original libebur128 notices. Formal releases remain separate.
Shared test artifacts are not releases. The older local verifier CLI
remains supported.

## Full matrix extension

The shared workflow now selects all eight native OBS32.2.0/33.0.3
targets using pin e9eb704. Linux retains 46 CTests and actual
archive/extraction checks, with the modern module-root layout on OBS33.
Windows/macOS compile the complete production Qt and libebur128 module;
the native tests that depend on Linux installer/UI behavior are not
claimed as native acceptance yet. All six native packaging fixture
combinations passed, including the notices. The Mac bundles are signed
ad hoc for test use, not notarized. Downloadable test binaries remain
enabled; no releases or source archive are automatically published.


## OBS33 regression follow-up

Hosted run 45929248597 (77a6d4a) produced seven binary artifacts.
All six Windows/macOS targets and Linux OBS32 passed. Linux OBS33
compiled, then failed four of 46 cases (dock-title-icons, dock-faces,
obs-routing, menu-augmentation). The follow-up preserves every case:

- OBS33 removes the Monitor Only state. Use the native boolean API
  when compiling against OBS33; preserve OBS32's three-state API.
  Reject Monitor Only on OBS33 rather than mutating audio track masks.
- Fit our title controls inside actual native header geometry, including
  compact 14–17 pixel titles, and re-read geometry after native buttons
  are suppressed.
- Enable the existing private menu-column adapter with matching headers
  for Qt 6.10.2 as well as 6.4.2. Exact runtime version checks remain.

Red compile checks for new monitoring and header-fit interfaces,
five focused tests, and the complete 46/46 local OBS32/Qt6.4.2 test
suite passed after the fix. OBS33 and Qt6.10.2 still require hosted
qualification; no native runtime acceptance is claimed for other hosts.

The restored SDK receipt is checked before caller compilation; an invalid
restore is quarantined and rebuilt from pinned OBS sources. Only a verified
cache miss is saved, before the caller runs. On macOS the adjacent restart
helper is architecture-checked, ad-hoc signed and independently verified
before the enclosing plugin bundle is signed. The Intel signing regression
was observed in run 46110039221; new hosted signing remains to qualify.

## Optional Qt Commander layout probe (Linux)

**Historical qualification:** the recorded runner targets the earlier seven-control graph and its screenshot landmarks. The current primary-control toolbar with its labeled **View** menu and node geometry require fixture requalification; use the native C++ probes above for current graph acceptance.

The external development-only [Qt Commander](https://github.com/tiefeiyu/qt-commander)
bridge can verify live widget geometry and actions without compiling a C++
probe module. With its locally built, matching Qt runtime and uv environment,
system Python python-xlib and Pillow, OBS, and Xvfb with XTEST installed, run:

```sh
"$HOME/src/qt-commander/.venv/bin/python" tests/native/qt-commander-layout.py
```

Optional `--plugin`, `--themes`, and `--runtime-root` select the complete
plugin directory, installed theme directory, and Qt Commander checkout.
The default tests the installed Aftermarket package. Each run starts its own
virtual display and disposable OBS profiles; it never attaches to an existing
OBS process. Only the spawned OBS window PID can be resized. Dark Horizon
and Rose Pine Dawn Love exercise the same 1450/1100/850/640/1450 px
sequence. Assertions verify actual distinct widths, no intersection with
native menu actions, containment, responsive hide/restore, popup search and
Escape dismissal. The checked-in synthetic OBS scene fixture (color sources
and two color correction filters only) also exercises source inspection via
Command Center, graph/list switching, the earlier seven toolbar controls
(fixture requalification pending for the current primary-control/View-menu
toolbar), orientation, fit-all, and Sources dock header geometry. The
inspector is also floated, resized on the isolated X11 display at
540/400/300/220/540 px, checked for positive canvas size and the earlier
seven visible non-overlapping controls, exercised
with Fit All at each width. At 1400 px, the probe locates six rendered
video sockets from a full-size graph screenshot and uses actual XTEST pointer
events inside the private Xvfb session: a wire reverses the two-filter order,
then a grip drag restores it. Qt Commander reads the inspector list after
each operation. The real OBS Edit menu undo/redo actions must restore and
reapply the order after the inspector's refresh cycle. Output-to-output
and self-wire drops must leave the chain unchanged. Free-position drag
must persist a custom position without reordering filters; reset must
clear that position. These pixel landmarks are deliberately limited to the
two qualified themes and synthetic fixture; a changed graph style may
require updating the probe. Finally, the inspector is redocked. Geometry,
filter-order JSON, popup and graph PNGs and OBS logs are retained under
the printed temporary evidence directory. This complements (does not replace)
the native C++ tests; it is not a bundled dependency or hosted CI gate.

### Reproducible qualification boundary

Qualified with Qt Commander 0.10.2 (upstream revision
`9f5c02ba8174c8090c1cf128d8ac8233c7faf2ae`), built against the local
Qt 6.4.2 runtime. The external tool passed 220 Python tests and its
linked native MCP smoke test before the isolated OBS qualification.
Build the matching runtime under its checkout using
`cmake -S tests/test-apps/linked -B build/linked -G Ninja -DQT_MAJOR_VERSION=6 -DCMAKE_BUILD_TYPE=Release`
and `cmake --build build/linked --target qt_commander_inject` after
`uv sync --locked`. The runner expects
`build/linked/qt-commander/libqt_commander_inject.so` in that checkout.
Use matching OBS and Qt versions; no global ptrace setting is needed.

The final probe at `32a5db6` passed both Neumorphic Dark Horizon and
Rosé Pine Dawn Love on Linux/X11, using the installed graph-era module
matching the staged `00ab46f` SHA256
`fe349f7244b8335d1fa7493343d9850cdc7f7a59d943f10d606d7721ae6f7ca0`.
It did not rebuild or qualify the newer diagnostics module.
The native graph order changed Warm → Cool to Cool → Warm on the valid
wire, returned on grip drag, and was verified again after Edit Undo/Redo.
Both free-placement runs saved the Cool node at (650, 118), preserved
filter order, then cleared the custom position on Reset. Results are
recorded in `graph-order.json`.

Qt Commander supplies live widget queries, native actions and screenshots.
QGraphicsItem ports are not directly exposed by the qualified bridge;
the fixture uses screenshot-derived socket landmarks and XTEST on the
private display. A theme or graph geometry change may require adjusting
the probe rather than indicate a production regression. Individual text
clipping, hover animation, mixed-media rejection, and restart persistence
were not qualified by this runner. Earlier C++ probes cover additional
cases independently. Keep the test script and fixture immutable for the
duration of each run; do not point it at a live session.

### Shared qualification candidate

Pin `47121f8` retains verified SDK cache behavior and the specialized Linux
restart-helper and notice checks. Shared CTest runs the actual inventory
with the original 60-second per-case timeout, and the Rust packer writes
and reads back the staged archive before the existing extraction checks.
Standalone `verify-linux.sh` requires `OBS_CI_ENGINE_ROOT` pointing to
a built shared engine checkout. The December 15 checkpoint records
hosted results for the current pin.

### Shared transform inspector portability

The canonical Unscene revision `d108884af7a935454c160c5eb1210451c5c0ef58`
is vendored using `scripts/sync-shared-inspector.py`; `origin.json` records
its exact SHA-256. The regression checks 300px and 250px layouts at 30px
font size, no horizontal overflow, checkbox caption interaction, restore
to horizontal numeric pairs, precise unchanged values, and locked items.
All native matrix legs now run this portable test with the full Linux-only
suite disabled (`-DAFTERMARKET_SHARED_INSPECTOR_TEST=ON`). This is widget
qualification, not an OBS host runtime claim. The prior candidate passed
all eight hosted legs in run 47474494196; the synchronized revision needs
its own hosted run.


## Release candidates

The Linux OBS 32.2.0 job exports a corresponding source candidate from
the committed tree, with a manifest matching the native module, restart
helper and notice payload. The export test verifies exact file inventory,
Git blob bytes and executable modes. Development guidance and workspace
continuity files are excluded; the pinned libebur128 source and notices
remain included. The existing native test floor and platform package
verification are unchanged.

Use **Audit release candidate** to recheck the exact successful CI run
without modifying release metadata. **Prepare release draft** requires
explicit redistribution review and creates a draft pre-release only.
Publication remains a separate maintainer decision.
