# Active work

## 2026-12-20 — Native plugin hardening pass

Spatial live ink now declares `OBS_SOURCE_SRGB`, implements
`video_get_color_space` as `GS_CS_SRGB`, and draws through the supplied
effect with sRGB framebuffer/texture binding. Filter graph and transform
colors use canonical `vec4_from_rgba`/`vec4_to_rgba` helpers instead of
manual packed shifts. Off-air frame limiting now null-checks settings,
verifies attachment through filter enumeration, and distinguishes stored
settings from deferred runtime update. CMake verifies the libobs API
against the tested 32.2/33.0 matrix from `obs-config.h` unless explicitly
overridden; module load refusals log their specific cause, and README
records that strings are English-only. 62/62 CTests, 37/37 isolated
spatial-tools checks and 99/99 native-window graph checks pass on Linux
X11. No install, restart or push; the installed module remains the prior
verified build.

## 2026-12-20 — Filter graph visual summaries and compact forms

Expanded forms over twelve controls are bounded in a scrollable settings area with a scrollbar-aware width budget; wheel over the form scrolls it instead of zooming. Narrow hosts below roughly 90% fit scale switch cards from 278 to 220 logical pixels and reflow property rows into stacked captions/controls. Primary toolbars insert a subtle divider between the zoom cluster and fit/view controls in both graph hosts. Node subtitles show `Node N of M`; collapsed and overview cards show an elided one-line summary of up to three readable scalar values (non-auxiliary nodes, bounded to chains of 64). 62/62 CTests, isolated OBS native-window 99/99 and default filter-graph 115/115. Linux X11 only; no install or restart. Independent detached property inspector and further navigation additions remain open.

## 2026-12-19 — Restore Studio preferences on startup

The shared fixed/docked Studio toolbar saves the last explicit display
choice; PiP stores its relative canvas position after a completed drag.
Unrecognized values use the native defaults. Recalling an arrangement
does not replace the startup choice, and startup does not enable Studio
Mode or dock the preview. The old build reset both values on a fresh
process. The fixed build passed all 34 isolated OBS 32.2.0/X11 checks,
including a second real process at a different window size with the same
profile, and all 62 CTests. No push or release.

## 2026-12-18 — Keep the MIDI target selected after source renames

MIDI Control restores the chosen action by kind and stable binding, not its display label. An isolated OBS probe selected Mute, renamed the source, and checked that the refreshed label still referenced the same source UUID and Mute rather than Volume. The old module failed that check; the fixed module passed all 29 native MIDI checks, mapping persistence, and 62 CTests. No normal install or push.

## 2026-12-18 — Exact MIDI input batch limit

The GUI poll accepts exactly 256 ALSA events and uses one nonblocking lookahead to distinguish that full batch from overflow. A 257th queued event or ALSA ENOSPC still drops input and preserves the manager's panic/reconnect path. The new Linux regression failed on the old boundary and passed after the fix. On an isolated ALSA client with an enlarged input queue, 255 and 256 passed and 257 overflowed. All 62 CTests and 28 isolated OBS MIDI checks passed, including HyperDSP audio, unplug panic/reconnect, and emergency mode. Physical USB burst behavior was not tested. No normal installation or push.

## 2026-12-18 — Studio controls in the fixed preview

The native central canvas and optional preview dock share one Studio controller. Switching hosting preserves the selected view; ordinary (non-Studio) preview remains visible. Dock arrangements remember fixed or docked display preferences without enabling Studio Mode. The native probe first reproduced missing fixed controls on the previous installed module, then passed all 31 checks on OBS 32.2.0/X11, including real separate red/green monitor pixels, native T-bar transition, fixed PiP preset recall, mode exit/re-entry, and pre-existing docked paths. All 61 CTests passed, including reloading a fixed PiP preset from disk. The verified module was atomically installed with a rollback package, without restarting the running OBS process or publishing. The running session keeps its previous module until restart. Windows, macOS and Wayland are unverified.

## 2026-12-15 — Documentation reconciliation for publication

Audited the 20-commit main range against the current implementation and shared workflow. README, user guide, dock layout reference, CI qualification, graph performance boundary, backlog, galleries and project overview describe the current supported controls. Corrected conflicting endpoint, bypass, action-button, layout and CI-floor statements. Included only an isolated synthetic OBS screenshot. Historical qualification records retained; older Qt Commander fixture requires requalification for current toolbar geometry. Fresh build and 61/61 CTests, 88/88 native Filters checks; prior same-code Inspector 113/113. Relative link checks passed. No runtime edits in this documentation checkpoint.

## 2026-12-15 — Dense graph toolbar, contrast and navigation preview suspension

User screenshot: toolbar buttons too large, icons too small, nodes blend into canvas; pause preview when dragging/zooming. Shared controller diameter now 30 logical px minimum, font-responsive square geometry, 75% icon sizing and compact percentage text. Native assets retained. Cards use 16% foreground lift from canvas, stronger border/header tint and accent strip; bypass opacity 72% instead of 60%. Both graph preview paths skip interaction; native display hides immediately on navigation and resumes after 180ms quiet; underlying source unaffected. RED 4 failures (zoom/drag suspension, density, painted contrast). GREEN 88/88 native Colorway, 113/113 Inspector, 61/61 CTests. Inspected dark and simulated light palette captures /tmp/am-filter-graph.j787aZ. Native dark card body #3e3e3e vs canvas #212121, formerly identical. Actual native display hide/render lifecycle qualified on Linux X11 only; no measured GPU performance claim. Logs /tmp/am-graph-polish-{red,green,dock,ctest}.log. Install verified build with rollback, no push/restart.

## 2026-12-14 — Empty canvas panning and movable graph endpoints

User reported left-drag on empty canvas fails when zoomed out, requested movable Input/Output. Explicit left blank-space pan uses same independent navigation extent as middle pan, tracks initiating button, preserves middle header fold and socket/editor handling. Reserved @source/@output layout IDs join bounds, collision detection, tidy, saved positions and minimap; only draggable in Free mode, never selected as a native filter or passed to reorder/remove actions. Body drag below 50%, header/grip at editable scale; endpoint focus does not change filter selection. Saved per source and orientation, reset clears endpoints. RED native four failures, GREEN 83/83 Colorway native graph, 113/113 Source Inspector, 61/61 CTests. Native endpoint drag and orientation reload verified; no independent process restart endpoint persistence test. Existing two unattributed native shutdown leaks. Logs /tmp/am-endpoints-{red,green,dock,ctest}.log. Install verified build with rollback, do not restart active OBS or push.

## 2026-12-14 — Tabbed source editor and default native Output monitor

User reported missing graph preview and low-zoom interaction, and suggested unified Options/Filters tabs. Installed binary hash differed from verified ff68f12 build; installed that checkpoint with rollback before further work. Opt-in Tabbed Properties / Filters in Settings > Aftermarket > Panels, persisted in rules.json, native Apply/Cancel. Adds QTabBar to native top-level dialogs and switches through native close/open for same verified source UUID and collection at prior window geometry; does not embed or maintain parallel transactions. Native Save/Discard/Cancel preserved and conflicting other-source editor left untouched. Native Filters Output monitor defaults enabled when original OBSQTDisplay is available; Inspector capture remains optional. RED 6 missing tabs/default checks, GREEN 8/8 actual native source-editor checks incl dirty Cancel/Save and other source preservation, 78/78 native Colorway graph checks incl low-zoom drag/wiring and real preview pixels, 61/61 CTests. Logs /tmp/am-source-tabs-{red,final,native,ctest}.log. Existing two unattributed OBS shutdown leaks. Native dialog switching not seamless same-widget host; graph-specific session state may reset when reopened. Native X11 validation only.

## 2026-12-14 — Circular single-row graph controllers

User screenshot requested icon-only single row with circles, no oval compression. Both graph hosts share fixed square diameter responsive to font/theme; native OBS icon classes retained, graph-specific glyphs sample actual styled label ink. Zoom percentage remains text. Single horizontal scrolling row includes List/Graph switch, with no wrapping/compression; dock validated at 420px including access to last button. Fixed focus clipping exposed by larger canvas using padded node bounds and independent navigation extent. RED native row check; GREEN final native Colorway FluffyDark 78/78, Source Inspector 113/113, CTests 61/61. Screenshot /tmp/am-filter-graph.Ej2Ks6/native-graph-minimap.png inspected, all 16 native controls 44x44 aligned in test theme. Logs /tmp/am-round-toolbar-{red,green2,final-native,dock2,final-tests}.log. No install/push.

## 2026-12-14 — Native graph controller toolbar

User clarified toolbar zoom/fit/graph controls and correct OBS assets. Both graph hosts now use shared OBS btn-tool and icon-* theme classes with built-in resource fallback, matching theme-specific plus/minus, orientation, revert, refresh and trash art. Fit node / Fit all / Focus / Map labels remain where no exact native asset exists. Orientation shows current flow; centered toolbar zoom, cursor-anchored wheel zoom, live clickable percentage (100% reset), Source Inspector Map parity. RED four toolbar behavior checks; GREEN 76/76 default native run, 77/77 Colorway FluffyDark native run including exact icon pixmap comparison, 61/61 CTests. Native screenshots /tmp/am-filter-graph.6uvTw8/native-graph.png and /tmp/am-filter-graph.eZoGka/native-graph.png. Logs /tmp/am-toolbar-{red,green,colorway,ctest}.log. Source Inspector shares controller code but no separate final native run. No install/push.

## 2026-12-14 — Filter graph button behavior and polish

User asked to fix graph buttons (no specific symptom supplied). Graph now supports visible default-type OBS_PROPERTY_BUTTON actions as full-width native callbacks; re-resolve owner/filter/schema, enabled state and exact revision before invocation. URL buttons retain native List handling. Callback bool requests refresh, not success; no fabricated Undo for side effects. Deferred rebuild and guarded host/view lifetime. Improved button hover/pressed/checked feedback and reused CompactActionButton for zoom/toolbar and disconnect controls. RED real viewport action absent; GREEN 72/72 native window checks and 61/61 CTests including stale, hidden, disabled, unrelated and detached action rejection. Final guarded build logs /tmp/am-graph-buttons-final-{build,ctest,native}.log. Separate Source Inspector interaction and alternative themes not runtime-tested. No install/push.

## 2026-12-14 — Reuse the native List preview inside the Output node

User pointed out native Filters List already previews the source. Native graph now temporarily reparents that same OBSQTDisplay into viewport overlay aligned to the Output placeholder; restores original parent, layout index/stretch/alignment, min/max and mouse transparency on disable/hide/List. No CPU image readback or extra capture for native host. OBS owns display rendering/cadence; no output-active pause for native display. Hide native surface if clipped, too small, under minimap or during node/wire drag. Source Inspector retains prior opt-in idle-only capture because it has no native preview. RED native identity/pixels failed prior build; GREEN actual native widget identity, color change, bypass restoration, wheel-zoom geometry, active List restore/reopen and toggle off; 61/61 CTests. Native final log /tmp/am-native-output-final.log (70 expected), prior 67/67 run; X11 only, active-output runtime not separately exercised. No install/push.

## 2026-12-14 — Optional post-filter Output node preview

User requested video preview in Output node. Shared graph adds video-only Preview toggle and context action, session-local off by default; bounded 256x144 aspect-preserving RGBA capture at 4 Hz, GUI-thread reuse of texrender/stage workspace, filtered source UUID (not Program), no new showing/active refs. Skip hidden/offscreen/drag, pause on active OBS outputs and stream/record/replay transition events. RED four missing-monitor tests; GREEN 65/65 native Filters checks including actual red source pixels, hue-shifted output, bypass restoration and toggle removal. Prior low-zoom Source Inspector regression completed 112/112. Live-output pause and non-Linux backend not separately exercised; extra render/readback can still cost GPU time while idle. Logs /tmp/am-output-preview-{red,build,green,ctest}.log. No install/push.

## 2026-12-14 — Graph manipulation at overview zoom

User reported nodes would not drag when zoomed out. Removed blanket sub-50% left-click/port cutoff; below 50%, body/title/grip drag and typed wires remain active, embedded property editors protected, double-click focus retained, context actions available. Port hit radius scales down with zoom and exact ties do not choose arbitrarily. RED both native low-zoom tests failed; GREEN real wheel zoom to 32.7% and free node move (147 scene pixels), unchanged native order/gamma, low-zoom wire at 35%, native window 61/61 and CTests 61/61. Logs /tmp/am-lowzoom-{red,green2,ctest,dock}.log. Separate Source Inspector run started; check log for final result. No install/push.

## 2026-12-14 — Stable responsive property columns

User requested dynamic settings not rearrange on value edits and adjustable earlier columns. Reflow is gated by outer window width; reserve scroll width and cache equivalent native form plans per live property view and schema, independent of current values. Native structural changes get a fresh plan; existing layout does not repack on ordinary edits or group fold. Added persisted Preferred column width (180–420 px, default 240 vs old 280), native Apply/Cancel and runtime adapter. Regular tests 61/61 and real Colorway native section probe 21/21; native slider change triggered actual OBS property rebuild with matching slots and column count, and 860px dialog fits three columns. Source/filter settings fixture also covers scrollbar, new combo choices, resizing and preference changes. Native probe initially timed out because new edit made Properties dirty; accept fixture through native OK before reopen, final exit 0. Native settings that actually add/remove fields can still require layout changes; filter splitter-only movement without window width change is not a reflow trigger. No install or push. Logs /tmp/am-stable-columns-{focused,ctest,native3}.log.

## 2026-12-14 — Preview-first Studio picture in picture

User specified large Preview, small Program; on switching, Program shrinks revealing Preview behind it. Added PiP view mode, existing program pane temporarily removed from layout but kept as native sibling above full preview, drag title for normalized inset anchor and bounded size, 220ms motion from previous Program geometry respecting layout-motion setting. Scoped suspension of unique OBS PreviewProgramSizeObserver while asymmetric, restore original layout/constraints/label policy and observer on exit. Saved dock layouts accept pip mode, anchor session-local. RED missing mode; GREEN 61/61 CTests including intermediate animation geometry and persisted mode, 24/24 isolated native checks with red Program/green Preview screen pixels, scene isolation, drag, original widget and transition restoration. Actual capture /tmp/am-dock-layout-fidelity.CisfgX/studio-pip-screen.png; logs /tmp/am-pip-delivery-{build,ctest,native}.log. Native validation Linux X11; animation intermediate tested in Qt fixture, real OBS native tests motion disabled. No install/push.

## 2026-12-14 — VJ-inspired horizontal Studio view

User asked to reference VJ software for the horizontal Studio layout. Reviewed Resolume monitor/deck layouts and VDMX two-channel mixing reference; retain OBS ownership of both displays and native transition controls. Wide dock gets painted green/red role markers with reversible label indent, original T-bar grows to at least 220 logical px and stretches in scrollable strip; Fader button scrolls to it without writing its value. Restore original minimum/stretch/indent when narrow or undocked. No extra renderer, persistent A/B buses, clip launcher, or independent FX decks. RED focused panels test; GREEN 61/61 CTests and 19/19 isolated native layout checks including colored marker pixels, fader identity, actual OBS manual scene transition, compact/fixed restoration. Native expanded source toolbar imposes ~921px minimum on this theme; narrow check used OBS Source Toolbar visibility toggle and restored it. Visual capture /tmp/am-dock-layout-fidelity.ivlEYD/studio-vj-wide.png; logs /tmp/am-vj-final-{build,focused,native,ctest}.log. Linux X11 only. No install or push.

## 2026-12-14 — Compact and readable filter property rows

Short slider captions, tracks and exact numeric controls now share a row when measured label/number/track widths fit; reserve at least 80 logical pixels for the track and the numeric editor size hint (minimum target 88). Long captions and wide controls stack instead. Non-slider compact rows use a common label width floor; group spacing and card padding tightened without reducing font size. File/font/multiline controls retain full width. RED old graph failed compact slider test; GREEN 59/59 native Filters, 112/112 Source Inspector (including long-label Hz slider fixture), 61/61 CTests, 8/8 real HyperDSP–Framerot modulation checks. Inspected real magnified color correction capture; DDSP and other themes/DPI not separately qualified. Logs /tmp/am-compact-{red,green,dock,ctest,modulation}.log. Prior zoom checkpoint fd6c858 committed separately. No install/push.

## 2026-12-14 — Sharp magnified graph controls

Graph-local vector checkbox and chevron drawing replaces blurred theme assets while preserving Qt controls, native hit testing, palette and value callbacks. Explicit no-cache proxies and filtered/text-antialiased view. Before/after actual 200% capture inspected; expensive supersampling experiment discarded because little benefit. RED zoom-quality assertion, GREEN 57/57 native Filters, 111/111 Source Inspector and 61/61 CTests; logs /tmp/am-zoom-vector-{native,dock,ctest}.log. Zoom limit 200% unchanged. No install/push.

## 2026-12-14 — Dim bypassed graph nodes

User requested disabled nodes dim. Shared graph card proxy and grip now use 60% opacity when bypassed, full opacity when enabled; node selection, editing, ports and native order remain intact. RED old module failed dim and external bypass checks; GREEN 55/55 native Filters checks, 61/61 CTests. Three new checks cover selected bypassed node, checkbox re-enable and external OBS bypass, with unaffected neighbor at full opacity. Source Inspector shares implementation but its separate native probe was not rerun. Logs /tmp/am-dim-{red,build,green,ctest}.log. No installation or push.


## 2026-12-14 — First visual control-signal connection

- Purple typed control lane for UUID-aware Framerot Instrument Packet editing → existing HyperDSP multiband transient route. External producer cards use parent/filter UUID pair; drag writes only existing receiver source/filter settings, native undo/redo, disconnect preserves depth/manual values. Revalidate candidate eligibility at drop; no arbitrary live OBS setting writes. Native Framerot retains signed contour mapping and stale fallback.
- RED all eight native modulation assertions on old modules; GREEN actual Aftermarket + freshly built Framerot + installed HyperDSP, 8/8 native modulation checks including discovery, typed wire, order, undo/redo, observed effective signal, rename, disconnect and stale provider refusal. Redo exposed OBS reset_settings changing JSON member order; history compares parsed objects plus exact libobs numeric types/values, preserves array order and rejects changed/missing keys. Focused tests cover reordered nested objects, large integers, numeric types, array order, malformed snapshots. Full build and 61/61 CTests passed. Logs /tmp/am-modulation-{red,green2,final-ctest}.log. No installation or push.
- General per-parameter registry, scalar fanout, range/curve/smoothing UI, live readout and other provider routes are still unimplemented. Linux isolated OBS test only; two existing unattributed shutdown leaks remain.


## 2026-12-14 — Requested cross-plugin control signal routing

Mat wants the level/output of one plugin to drive a parameter of another, normalized as appropriate, in the context of the native Filters graph. Existing native chain sockets and auxiliary texture/audio taps are not the generic capability. Owner direction: reuse Synapse/Renderloom's existing provider contracts, with Aftermarket as the patching UI. Canonical modulation mapping helper and Framerot adoption are verified separately (see ../renderloom/docs/modulation-map-v1.md and ../framerot/ACTIVE_WORK.md). General graph control ports, provider discovery across sources, per-parameter compatible destination registry, mapping/range/curve/smoothing UI, live status, route ownership/persistence and native integration are not implemented. First candidate is one proven provider-owned route (HyperDSP -> Framerot or Sound/Sight -> HyperDSP); do not repeatedly rewrite arbitrary OBS settings, conflate audio/video wires with modulation, or store effective values over manual bases. This is requested scope with proposed implementation details, not a completed feature.


## 2026-12-14 — Filter graph native slider and compact property rows

- User clarified middle-click the node header, not the body. Header press/release below Qt drag threshold toggles folding; middle drag from any location pans. Fold hides settings and redundant native-editor button, retaining bypass, type and typed connections. Shared implementation preserves per-node/overview expansion semantics.
- Read actual native numeric slider kind via libobs property metadata; bounded step-index mapping supports integer and float sliders alongside existing precise spin editors. Slider drags preview numeric value, release revision-checks one native history edit; same-schema value refresh synchronizes both controls in place. Non-slider short labels and suitably sized editors share a row, wide/long controls stay stacked. Unsupported controls still use native editor; no arbitrary button callback invocation.
- RED native-window header folding and slider edit/undo failed against old binary. GREEN 52/52 native Filters checks (header fold/unfold/pan, float slider edit and undo), 111/111 Source Inspector graph checks including compact combo row and slider layout geometry, 61/61 CTests. Logs /tmp/am-graph-controls-{red,build,green,ctest,dock}.log. Float slider drag was driven through Qt slider API; physical slider pointer drag, integer slider-specific gesture, DDSP exact fixture and cross-platform runtime not separately qualified. Two unattributed native shutdown leaks remain. User guide updated. No installation or push.


## 2026-12-14 — Native filter graph canvas gestures

- User priority: ordinary wheel zoom, middle-button pan, and vertical node placement. Wheel zoom anchors at actual cursor event coordinates and does not dispatch wheel changes to embedded fields. Middle pan expands view navigation extent independent of actual graph bounds; Fit/All/Focus reset navigation extent. Minimap maps content, not transient empty navigation space. Free placement accepts signed coordinates within existing bounded magnitude; graph rect includes negative node positions. Native Filters defaults to Free; Source Inspector retains its automatic default, with shared gestures and optional Free. Visual placement preserves native processing order; port wiring and explicit automatic-mode title dragging still reorder.
- RED old build failed default Free, wheel zoom, fitted-graph pan and upward placement. GREEN 47/47 native Filters checks, 110/110 native Source Inspector checks, 61/61 CTests. New tests cover cursor-anchored wheel zoom, unchanged gamma, reverse wheel, pan in fitted canvas, and upward placement with unchanged native order. Logs /tmp/am-graph-gestures-{red,build,green,ctest,dock}.log; native dialog /tmp/am-filter-graph.R2eL8j and dock /tmp/am-filter-graph.Fgl1QL. Linux isolated Xvfb; two unattributed shutdown leaks consistent with earlier native runs. Negative-position restart persistence not independently tested; existing saved-layout checks pass. No installation or push.


## 2026-12-14 — Compact filter graph overview

- Shared FilterGraphView Overview toggle in native Filters and Source Inspector; collapses property forms and redundant native-editor buttons while preserving selection, bypass, typed ports, auxiliary connection rows, and native processing order. Per-node expansion in overview is independent from regular detail folds. Enter fits the chain; exit restores normal folds and fit-width. Explicit toggle, not a changed default; source/mode changes reset temporary overview expansion. Per-node folds invalidate only the affected card.
- RED three new native Filters checks failed on the old binary. GREEN full build, 61/61 CTests, native Filters 42/42 including compact geometry, individual expansion/order preservation, and restoration; native Source Inspector graph regression 110/110, exit 0. New dock toggle wired to shared implementation, not independently exercised in that probe. Linux isolated Xvfb only; native Filters shutdown reported two leaks, consistent with earlier recorded host runs, not attributed. Evidence: /tmp/am-graph-overview-{red,build,green,ctest,native-dock}.log; native dialog /tmp/am-filter-graph.AhMg8h, dock /tmp/am-filter-graph.Eupkob. User guide updated.
- Broader visual redesign remains open: bounded/independent property inspector for very large forms, responsive compact widths, toolbar grouping, navigation and richer useful node summaries. These are proposed follow-ups, not implemented or locked designs. No install or push.


## 2026-12-11 — E-12 persistent native property-section folding

- Add optional bounded QSettings presentation store property-sections.ini (max 4096 collapsed keys; expansion removes key). Scope includes collection filename token, native dialog kind, exact unique title-resolved source UUID/type or unambiguous selected filter UUID/type verified against parent. Reuses property-preset native target lookup helpers. Hash unique hierarchical section-title path; no guessed positional identity or private OBS object access. Defer read/restore until native property container is installed, revalidate captured key on click. Unresolved/duplicate scopes remain live-only. Native checked groups and values unchanged. Disable/teardown restores captured visibility without clearing saved preferences. Avoid holding group hash iterator across nested widget show/hide events.
- RED missing persistence constructor. GREEN Qt persistence across container replacement and adapter recreation, source isolation, duplicate title refusal, unresolved fallback, original hidden row and disable restore. Full build and 61/61 CTests. Native 20/20 real source Properties/section reflow tests: persisted collapse, update_properties recreates group and restores, dialog reopen, second source isolation, expand clears and refreshed expanded. First filter-only probe segfaulted before assertions; changed fixture to register synthetic filter after startup and use ordinary color source attached to scene (existing fixture pattern); no definitive crash attribution. Final native Filters 7/7: two filters with same titled group, save collapsed, select other expanded, reselect first collapsed, expand and reselect expanded; both successful native runs exit 0. Logs /tmp/am-e12-{red,build,focused,tests,native,filter-native,filter-native2}.log; source root /tmp/am-section-layout.kUuJkM; filter root /tmp/am-section-layout.cYW4bw.
- E-12 core complete. Disk persistence verified across Qt adapter recreation, not full OBS process restart; actual duplicate/ambiguous scope tested in Qt, filter dual-current-selection refusal not native-qualified. Group titles are not authoritative native property IDs; translation/schema rename can miss old preference. New presentation store not included in existing strict v2 workspace-checkpoint inventory (no silent format migration). Linux X11 only. Docs/backlog updated. All ranked top ten have implementation checkpoints, E-31 remains constrained by stock OBS identity API, E-02 full recording popup qualification outstanding. No installation or push.


## 2026-12-11 — E-22 filesystem-invalidated rules cache

- Rules::refresh uses metadata stamps and caches valid parsed configuration and last attempted bytes. Unix device/inode and nanosecond mtime/ctime, portable Qt metadata fallback. File watcher invalidates on changes, directory watcher debounces reconciliation, one-second periodic watch/metadata recovery and five-second content verification. Re-arm by filesystem identity as well as registered path. Reject read errors or changing identity during read, retain last-good on malformed/missing content. Revision tracks valid content changes so periodic recovery applies gradient/texture configuration only when needed. Mutations still read fresh disk, validate, compare before QSaveFile commit, invalidate cache on successful save. No new guarantee of atomic compare-and-swap against non-cooperating editors.
- RED test missing cache diagnostic API. GREEN focused tests: 2,000 unchanged getters cause zero extra file reads, immediate same-size in-place and atomic replacements, malformed JSON stays last-good and refuses mutation, deletion/recreation, fresh transactional merge, watcher update without getter. First expanded regression exposed stale registered directory path after rename (60/61); rearm on file/directory identity fixed recreated watch. Final 61/61 CTests, native menu-settings 3/3 (existing integration smoke; cache-specific behavior tested in real Qt/filesystem fixture), OBS_EXIT=0. Logs /tmp/am-e22-{red,build,focused,final-build,final-tests,rearm-build,rearm-focused,rearm-tests,native}.log; native root /tmp/am-menu-settings.CXTtod.
- Core E-22 complete. Metadata syscalls remain; CPU savings and Windows/macOS behavior unmeasured. Existing GUI-thread usage contract and compare/commit race remain. Next E-12 persistent property-section collapse. Local checkpoint; no installation or push.


## 2026-12-11 — E-31 conservative UUID-anchored mixer identity

- Stock OBS source inspection: VolControl holds private OBSSource and inline GetSource(), no public Qt-invokable UUID getter. No private layout/offset or positional assumptions. FrontAudioControls first exact unique name match anchors each native widget to UUID for attached lifetime; mismatched/missing/ambiguous current names suppress controls without reassigning the anchor, subsequent same-UUID reconciliation restores controls. Root managed flag/current UUID/name published and removed on detach or leaving mixer. Pan/sync edits recheck live name uniqueness and UUID before dispatch. Native rename with same UUID retains controls.
- ObsAudio managed meter requests keyed by UUID with expected name and weak source; no fallback for stale/unresolved managed widgets. Legacy unmanaged read-only requests use exact unique-name enumeration in maintenance, never direct ambiguous name lookup or per-frame OBS enumeration. Existing bounded deferred attachment and cached envelope semantics retained. Initial name matching remains a heuristic, not native authoritative identity; fresh widgets/reattach require discovery again.
- RED Qt test failed missing root identity, native meter baseline failed stale-label and unresolved-no-fallback checks. GREEN full 61/61 CTests (stale old-name reuse before edit, ambiguity, restore original anchor, same-UUID rename), native 10/10 front refresh/UUID/real source rename, 11/11 meter probe (production adapter with explicit root identity fixture), 8/8 scene order. Native sessions exit 0; front scan counts still 0/2.2s idle, 1/10 sync events. Logs /tmp/am-e31-{red-build,red,build,focused,meter-red,meter-build,meter-green,tests,native,order}.log; meter root /tmp/am-motion-audio.9vjcr0, front /tmp/am-routing-history.GBwgIv, order /tmp/am-mixer-scene-order.UwAJF7. Actual ambiguous/reused-name race tested in Qt fixture, not native duplicate name injection. No full direct native UUID discovery or Windows/macOS runtime claim.
- E-31 conservative stock-compatible scope checkpoint. Direct initial native UUID discovery remains blocked by public interface; a supported explicit host UUID property/API would be the appropriate follow-up. E-51 already implemented; next ranked E-22 rules cache. Docs/backlog updated. Local checkpoint, no install or push.


## 2026-12-11 — E-23 native front mixer reconciliation

- Extend shared native signal generation to balance/sync; NativeAudioSettings query synchronizes weak subscriptions even when AudioBus is hidden. Front mixer checks generation/topology/known row order at 200 ms with a five-second fallback, suspends poll while hidden, invalidates on show, native child changes and scene/transition events. Preserve edit/release refresh and independent grid layout handling; no GUI work on libobs callbacks.
- RED missing front generation API; GREEN Qt idle/coalescing/external pan and sync, hidden/reopen and native child lifecycle checks; libobs front query subscriptions independently verified. Native real front 8/8 (0 scans in 2.2 s idle, 1 scan for 10 sync events, retained existing adjustment widgets across edits and neighbor add/remove, hidden/reopen). Native grid 10/10 on first green. Scene-order probe exposed first_restored failure (7/8), previous binary passed 8/8; initial dirty-scene fix insufficient, transition completion invalidation plus cheap saved-order drift check restored 8/8. Final build 61/61 CTests, 8/8 front, 20/20 AudioBus, 8/8 scene order. All final native runs exit 0. Evidence /tmp/am-e23-front-{red,build,focused,final-tests,native,grid,order,order-baseline,order-fixed,order-final,qualified-tests,qualified-front,qualified-routing}.log; final front root /tmp/am-routing-history.ygIgtd, routing /tmp/am-routing-history.bdnkyh, order /tmp/am-mixer-scene-order.MANj1s.
- Core E-23 complete. Real device-send 31/31 passed preceding AudioBus checkpoint; not rerun on final front build. Grid probe passed before final scene-order correction. Measurements count authoritative scans, not CPU, paint time or FPS; fallback remains for missing signals, cross-platform runtime unqualified. Docs/backlog updated. Next E-31 UUID-anchored mixer identity (do not guess ambiguous native identity). Local checkpoint; no install or push.


## 2026-12-11 — E-23 AudioBus generation-driven reconciliation

- Atomic route generation from libobs global source lifecycle/rename/audio activity/filter topology and local audio mixer, monitoring, mute, enable, update and filter signals. Callback only increments generation; GUI thread manages weak subscriptions and disconnects on teardown. Subscriptions sync after actual route scans, no separate idle source enumeration. AudioBus samples generation before scan to retain in-flight invalidations, compares cached mixer order, checks at 200 ms, falls back after five seconds, immediate explicit/show refresh; hidden route and level timers stop. Existing independent device enumeration on show/explicit refresh unchanged. Native front mixer still uses previous periodic reconciliation.
- RED missing generation API (initial test also had duplicate local variable, corrected); GREEN focused Qt generation coalescing, hidden/show and unannounced-change fallback, native libobs track/mute invalidation and disconnect. Full 61/61 CTests. Native 20/20 routing tests, measured zero authoritative scans during 2.2 seconds idle and one scan for ten track changes; external monitor reflected within 450 ms, hidden/reopen and history passed. Actual Audio Monitor backend 31/31 device-send regression passed. Both native sessions exit 0. Logs /tmp/am-e23-{red,build,focused,final-build,final-tests,native,device}.log; native roots /tmp/am-routing-history.HKU37Z and /tmp/am-routing-history.25nTEF. No CPU/FPS claim or measured old-binary scan comparison; signal-only coverage of every filter/device change not independently qualified. Linux OBS32 X11 only.
- Partial E-23 checkpoint. Next native front mixer reconciliation using shared generation and native widget lifecycle, preserving drag/edit behavior. Docs/backlog updated. No installation or push.


## 2026-12-11 — E-52 preview docking and Studio display preference

- Add optional preview metadata to v2 extended snapshots (docked boolean and validated auto/both/program/preview mode); earlier v2 extras without preview field retain canonical checksum and legacy preview behavior. Fixed snapshots require auto and no managed preview dock ID; docked snapshots require the managed ID. Preflight refuses missing unrelated docks and preview identity collisions. Apply expands panels/releases locks, configures managed preview, validates all required docks, restores Qt state and reapplies saved locks/collapse. Native Studio Mode and scene selection are not changed. Suppress ordinary first-float geometry helper during Qt state restore and invalidate queued placement via generation.
- RED previous module failed fixed-preview restore in actual Qt window. GREEN focused 3/3 and full 61/61 CTests. Native Workspace probe first two runs failed preview identity because main-window recursive lookup selected a different same-named widget; scoped lookup to original native central subtree confirmed actual canvas/preview identity. Final isolated OBS 13/13, exit 0, including fixed/docked, Program preference, top dock area, undo and previous lock/collapse checks. Evidence /tmp/am-e52-preview-{red-build,red,build,focused,tests,native,native2,native3}.log; final root /tmp/am-dock-layout-fidelity.Pf6znl.
- Core E-52 complete. Floating preview geometry suppression implemented but not independently runtime-qualified, preview-changing rollback failures and exact expanded sizes not separately tested; old workspace checkpoint dock-only restore unchanged. Linux X11 only. Docs/backlog updated; next E-23 event-driven mixer and patchbay refresh. Local checkpoint, no installation or push.


## 2026-12-11 — E-52 dock lock and collapse snapshot fidelity

- Add optional DockLayoutExtras (requested dimension locks, collapsed named docks) to snapshots, version-2 file when any extended row exists, checksum over Qt state plus canonical extras. Version-1 legacy rows remain readable and Qt-only; old builds cannot read v2. Validate IDs, bounds, duplicate collapsed IDs and lock/collapse conflicts. Capture/replace and one-level undo include extras via actual Panels/DockDimensions adapters, detached on safe-mode teardown.
- Restore preflights required dock availability, expands collapsed panels, releases active locks without persisting temporary unlock, restores Qt state, persists final live lock inventory in one QSettings sync, and reapplies collapse without animation. Restoring clears locks on live docks absent from saved lock inventory. Native min/max/content floors remain authoritative. Failed switch/undo attempts rollback including extras; warning no longer guarantees success when rollback itself fails.
- RED missing extended model/adapter API; GREEN focused real Qt lock/collapse/restore/undo tests, legacy read, missing dock refusal, correctly checksummed invalid Qt state rollback (live and persisted lock), metadata checksum refusal, full 61/61 CTests. Native isolated OBS actual Workspace dialog 7/7: seeded width lock on scenes, collapsed sources, Save current, read extended JSON, native unlock and expand, Switch to layout, Undo switch, all verified; OBS_EXIT=0. Logs /tmp/am-e52-{red,build,focused,final-build,final-tests,native}.log; native root /tmp/am-dock-layout-fidelity.vLS1ya.
- Partial E-52 checkpoint: preview docking/studio view mode not captured/restored yet, rollback failure after partial collapse/persistence not independently injected, exact pre-collapse expanded size not separately verified; legacy layouts still use Qt-only path. Checkpoint dock-only export/restore unchanged. Linux X11 qualification only. Docs/backlog updated. No installation or push.


## 2026-12-11 — E-02 HealthStats alert triage

- Context-sensitive Quick triage menu actions retain existing telemetry and open Production Output Monitor (network/congestion/reconnect/encoding), Plugin Diagnostics (render/resource/media), Historical Diagnostics (recording disk), or explicitly unmute a specific opt-in global Mic/Aux input. Typed callbacks keep HealthStats independent of libobs; latest sample/reasons drive actions rather than parsing tooltip strings. Microphone target captures slot 3–6, UUID, name and collection filename token; refreshed sample and native guard recheck identity, active output, enabled/routed/muted state before explicit unmute. Save on successful change, status feedback and immediate poll. Never automatic.
- RED missing typed action/target API; GREEN full build, 61/61 CTests including actual Qt menus with callback dispatch, same-name replacement refusal and alert recovery. Native 18/18 HealthStats checks include real disk alert opening Historical Diagnostics, settings and placement; 9/9 native microphone guard checks execute the shared production helper against actual OBS global output slots with controlled active-output input (inactive, wrong collection, replaced slot, renamed, unrouted, disabled, correct target and repeat refusal). Both sessions exit 0. Evidence /tmp/am-e02-{red,build,tests,native,final-build,final-tests,mic-guard,final-native}.log.
- Full recording-to-mic-popup qualification remains open: first isolated NVENC recording started but stalled before menu assertions, software encoder attempt timed out before recording-active assertion; identical software fixture against preserved pre-E02 binary also timed out. These are not counted as passing checks; no attribution of root cause beyond reproduced fixture failure. Logs /tmp/am-e02-mic-{native,software,baseline}.log. Replaced failing recording fixture with bounded native guard-only mode --mic-guard; Output Monitor and Diagnostics action dispatch qualified in Qt callback fixture, actual windows not independently invoked from native alert in this milestone. No production profile/device touched, no physical mic capture/streaming test. Linux X11 only.
- E-02 implementation checkpoint, with the qualification gaps above. Docs/backlog updated. Next ranked E-52 dock layout snapshot fidelity. No install or push.


## 2026-12-11 — E-53 independent device-send membership history

- Native managed independent send creation/removal undo/redo captures bounded full obs_save_source snapshots plus chain UUID/enabled sequence; existing disabled-send enable path also records membership history. Replay requires original collection token, source UUID, unique independent send ownership, exact expected chain and filter snapshot. Restore uses native private source loading, validates destination availability and existing desktop-capture feedback guard, refuses UUID/name collisions, restores chain position and explicitly restores enabled state before/after load. No default device substitution. Ambiguous duplicate, external and linked sends are refused at the backend, rather than removing an arbitrary managed filter.
- RED prior module failed removal undo/redo and creation undo. First GREEN creation undo/redo passed; disabled send restoration correctly refused because native loading reset enabled=true. Diagnostic isolated enabled as the only snapshot mismatch; explicit bypass restoration corrected it. Final build and 61/61 CTests, 31/31 native device checks with actual Audio Monitor plugin, 15/15 native track/monitor checks; both OBS sessions exit 0. Removal undo restores UUID/settings/disabled state and exact order between two real gain filters; redo removes it, new send create undo/redo retains UUID and settings, externally changed settings refuse stale replay. Silent fixture; no physical audio quality claim. Logs /tmp/am-e53-membership-{red,build,tests,green,debug,final-build,final-tests,final-native,track}.log; final device root /tmp/am-routing-history.uR1bgd, track root /tmp/am-routing-history.vIsuki.
- E-53 core complete. Cross-collection, removed-source, destination disappearance, duplicate and chain-conflict rejection and direct disabled-send enable replay not individually native-qualified. Linux OBS32 X11 only; OBS33 runtime and other platforms not qualified. Docs/backlog updated; next E-02 HealthStats alert triage. Local checkpoint, no installation or push.


## 2026-12-11 — E-53 independent device-send parameter history

- Added guarded native undo/redo for unique independent managed Audio Monitor filters: gain, pan, delay, mute/unmute and gain while muted. Full bounded user-setting JSON snapshots preserve mute metadata and saved gain; replay requires collection file token, public source UUID, filter UUID, enabled state, ownership, unlinked/non-parent-mute mode, unique device binding and exact expected settings. Readback verified; unchanged parameter writes do not create history. Stale replay logs a warning. Existing parent-source gain/mute remains untouched. Membership history remains separate.
- RED previous module: six direct parameter operations passed; all thirteen undo/redo and stale-history assertions failed. GREEN full build, 61/61 CTests and 23/23 native device routing checks using the actual installed Audio Monitor module copied into a disposable OBS profile, discovered local playback devices and a silent fixture source (no audio frames). Actual AudioBus context-menu spinboxes and mute action exercised; saved gain while muted and parent state verified, external settings change refused. No physical audibility/latency claim. Logs /tmp/am-e53-device-{red,build,tests,green}.log; green root /tmp/am-routing-history.M6ks8E. Duplicate, cross-collection and removed-filter replay guards implemented but not separately exercised in this native fixture. Existing 15 native track/monitor checks passed prior checkpoint, not rerun here.
- Remaining E-53: filter membership create/remove undo/redo, preserving complete snapshot/order and rejecting collisions; then full native routing regression. Linux OBS32 X11 only. Docs/backlog updated. Local checkpoint only; no installation or push.


## 2026-12-11 — E-53 AudioBus track and monitoring history

- Added native OBS undo/redo for track mask and monitoring mode edits; exact before/after values, source UUID, collection filename token, valid public/nonremoved audio source and expected-state guards. No-op connections/modes do not add history. Verified native readback before recording; replay saves native scene state and logs skipped stale entries. Frontend history enabled after loading and disabled at exit; standalone libobs test retains headless behavior. OBS33 monitoring compatibility follows existing compile/runtime guards; Linux OBS32 runtime only qualified.
- RED previous module failed all ten new history checks, while direct routing and monitoring edits worked. GREEN 61/61 CTests and 15/15 native routing checks through actual AudioBus canvas and OBS Edit undo/redo actions: toggle, drag connect, repeated-connect no-op, monitor and output, monitor only, external mask/mode mutation refusal. Native OBS exited 0; log confirmed both stale skips. Evidence /tmp/am-e53-{red,build,tests,green}.log; final root /tmp/am-routing-history.5K5fRQ. Cross-collection and removed-source replay guards implemented but not separately native-tested.
- E-53 partial checkpoint: device-send filter membership, parameter history and optional real Audio Monitor backend qualification remain outstanding. Docs/backlog updated. No installation or push.


## 2026-12-11 — E-01 native Cue Deck actions

- Implemented the ranked three-step MVP from the supplied E-01 specification: scene, source_mute (mute/unmute/toggle), mixer_group (existing mute/unmute/gain +/-3 dB commands), shared searchable + Scene / Audio picker, no dummy hotkeys. New native steps preserve the version-1 envelope and add a required collection filename token; existing three-field steps remain readable. Native UUID and main-canvas scene-list validation, public audio input validation, and shared mixer-group member/headroom validation before any step dispatch and again at dispatch. Studio Mode selects preview; normal mode selects program. Collection change cancels pending cue steps and refreshes labels; issued steps not rolled back. Native counts do not claim finished transitions. Scene-item visibility outside ranked three-step MVP.
- RED missing typed model/collection API; GREEN persistence, invalid IDs/scope, missing audio, wrong collection, and target removal after delay. Final full build and 61/61 CTests. Native isolated OBS 8/8 (actual picker creates scene -> 500 ms wait -> mic unmute -> mixer group +3 dB; checks authoring inert, wait ordering, actual scene/mute/gain, Studio preview-only, missing member/source preflight blocks scene). Logs /tmp/am-e01-{red,model-build,build,tests,native,final-build,final-tests,final-native}.log; final root /tmp/am-cue-deck.vEYKaB. Collection-change cancellation and mute/toggle variants not separately exercised in native fixture; Linux X11 only.
- Existing native mixer-group regression: both current binary and preserved pre-E01 module from /tmp/am-filter-graph.QTQCLA passed first 21 checks (group operations, gain, sync, pan, native undo/redo) then command_field=0; remaining four Command Center checks skipped. Reproduced baseline; no claim that full group probe passed, no unrelated production or fixture change. Evidence /tmp/am-e01-group-{regression,baseline}.log. New cue probe exercised actual existing group gain path successfully.
- E-01 ranked MVP complete. Docs/backlog updated. Next ranked E-53 native AudioBus undo/redo. Local checkpoint only, no install or push.


## 2026-12-11 — E-21 geometry reuse and measured qualification

- Incremental reflow retains graphics items by semantic keys: native and auxiliary socket tags, directed cable endpoint/media identities and node drag grips/lines. Recompute paths, rects, styles and metadata, remove unmatched old items; full reload remains scene clear. RED previous module failed reflow_socket_reused, reflow_edge_reused and reflow_grip_reused; GREEN all three marker-based identity checks and geometry positions passed.
- Final full build, 61/61 CTests, 110/110 general native graph checks, 14/14 HyperShader, 12/12 HyperDSP dynamics, 13/13 graph builder sidechain. All three companion paths still render/process real media and preserve card identity. Logs /tmp/am-e21-geometry-{red,build,tests,green,aux,sidechain,builder-sidechain}.log.
- Added isolated native --benchmark runner: 10 real color filters, 5 warm-up + 20 measured gamma edits, edit dispatch plus two GUI event-drain passes, native setting verification, guarded neighboring control identity. Preserved pre-E-21 binary 213.523 ms median / 218.051 ms p95 / 0 of 20 retained; current 98.912 ms / 104.973 ms / 20 of 20 retained. Both sessions passed setup and edit checks. 53.7% lower median; single local run per binary, software GL, not frame latency or CPU benchmark. Logs /tmp/am-e21-bench-{baseline,current}.log; method, binary hashes and limits in docs/filter-graph-performance.md.
- E-21 core ranked scope complete; endpoint and external-source shelf widgets still may be recreated, full reload/layout/theme changes and inconsistent snapshots retain safe fallbacks. Windows/macOS not qualified. Backlog updated; next ranked E-01 native Cue Deck actions. Local checkpoint only, no install or push.


## 2026-12-11 — E-21 auxiliary form and card reuse

- Auxiliary binding/eligibility/revision updates now synchronize a validated settings+auxiliary snapshot, retaining the affected card and its neighbors. Shared connection-row group builder; replace that group only when slot metadata changes and replace property forms only when their schema changes. Same-schema properties reuse the existing control synchronization path. Track auxiliary revisions even with no slots or collapsed forms. Clear/bind actions use the existing stale-revision guard and queue settings synchronization. Inconsistent snapshots fall back to affected-card reconstruction; auxiliary topology changes still use conservative card reconstruction. Geometry items are recreated when reflow is needed.
- RED previous module failed the new affected-card identity check with HyperShader. GREEN full build and 61/61 CTests, 107/107 general native graph checks, 14/14 HyperShader texture, 12/12 HyperDSP dynamics, 13/13 HyperDSP graph-builder. Real companion rendering and audio, bind/disconnect, history, stale routes and changed source eligibility/schema passed with both affected and neighbor card identities retained. General probe exited 0; two shutdown allocations also occurred in the prior no-Aftermarket control. Companion tests track card header identity, not each individual property widget through every dynamic schema. Evidence /tmp/am-e21-aux-form-{red,build,tests,aux-green,sidechain-green,builder-sidechain-green,general}.log.
- Remaining E-21: cable/socket/geometry reuse and measured performance. Linux X11 only. Docs/backlog updated. Local checkpoint only, no installation or push.


## 2026-12-11 — E-21 in-place modal value synchronization

- Same-schema non-auxiliary color/alpha, path, font and multiline buttons now share a value presentation helper between initial construction and in-place synchronization. Reopen dialogs from the current synchronized control value, retain opening revision and opening value for guarded acceptance; unchanged controls, cards and geometry retained. Schema change still replaces the affected form.
- RED prior module failed seven new native identity/reopen checks. First GREEN passed six, exposed existing Qt alpha initialization loss: standalone offscreen QColorDialog reproduced #80102040 becoming #ff102040 when initial color set before ShowAlphaChannel. Set current color after options; standalone probe confirmed correct RGBA after setCurrentColor. Final full build, 61/61 CTests and 107/107 native OBS graph checks, including alpha reopen after undo, multiline reopen latest, color/file/directory/font button identity, neighboring control identity and stale modal refusal. Logs /tmp/am-e21-modal-{red,green,build,tests,final-build,final-tests,final-native}.log; final native root /tmp/am-filter-graph.wrDEYY.
- Remaining E-21: finer auxiliary card/form synchronization, geometry reuse and benchmarked performance. Companion plugin-specific probes not rerun for this slice; prior milestone retained. Linux X11 only. Docs/backlog updated. Local checkpoint only, no install or push.


## 2026-12-11 — E-21 targeted auxiliary card invalidation

- Coalesce selective card invalidations; explicit full reload takes precedence. Auxiliary revision changes, binding/disconnection and source eligibility changes replace only affected filter cards via common snapshot/reflow path, preserving unrelated card/widget identities. Native binding validation and undo semantics unchanged.
- RED old HyperShader module path: original 12 native checks passed, new neighbor identity failed. Initial expanded test fixture missed the wire because disabled neighbor increased canvas height; corrected gesture framing to fit endpoints, then reproduced isolated identity loss. GREEN 61/61 CTests, 100/100 general native graph, 13/13 HyperShader texture checks (real pixels), 11/11 HyperDSP dynamics and 12/12 graph builder sidechain checks (real audio RMS dry 0.282843, wet 0.141419 and 0.141756 respectively). All three companion tests preserve neighboring card through binding, history, disconnect and stale route/source/schema changes. Companion binaries copied from current installed directories into disposable OBS profiles. Evidence /tmp/am-e21-aux-red2.log, /tmp/am-e21-aux-{build,tests,green,general}.log, /tmp/am-e21-{sidechain,builder-sidechain}-green.log.
- Remaining E-21: affected auxiliary card still reconstructed; finer form reuse, in-place modal value changes, geometry decoration reuse and performance benchmarks remain. Linux X11 qualification only. Docs updated; local checkpoint, no installation or push.


## 2026-12-11 — E-21 incremental filter chain reconciliation

- Same-source filter add/remove/reorder reconciles existing non-auxiliary cards by native UUID and unchanged row metadata. Remove obsolete card/revision/model/auxiliary entries, preserve unchanged widget/proxy identities and selection, create only missing cards and rerun the common geometry pass. Source identity/media changes and pending full rebuild retain conservative reset. Auxiliary cards are reconstructed on topology changes, and crossing the 12-filter automatic expansion threshold invalidates affected cards; threshold logic inspected but not separately exercised by native fixture.
- RED old module failed chain_reorder_identity, chain_add_identity and chain_remove_identity. GREEN full build, 61/61 CTests and 100/100 native graph checks, including reorder plus undo, external add/remove, removed card destruction and surviving neighbor identity. Existing stale guards, wiring, modal, dynamic schema and layout checks passed. Evidence /tmp/am-e21-chain-{red,build,tests,green}.log; native root /tmp/am-filter-graph.sOPREy.
- Remaining E-21: auxiliary-specific synchronization and direct in-place modal value updates; geometry decorations and endpoints still reconstructed on structural reflow. No measured performance claim; Linux X11 only. Docs/backlog updated. Local checkpoint only, no install or push.


## 2026-12-11 — E-21 dynamic property form synchronization

- Extracted the shared property form builder, retained each existing filter card/header/proxy on non-auxiliary schema changes or changed modal values, and replaced only the affected form. Reflow uses the existing geometry pass, retaining filter proxies while recreating endpoint/shelf widgets and port/edge/grip graphics. Same-schema ordinary value updates still retain all geometry. Snapshot/revision checks and original modal-open revision protection retained.
- RED old module failed dynamic_form_identity and dynamic_form_reflow. GREEN full 61/61 CTests and 97/97 native graph checks: actual dynamic property reveal retains the changed node proxy/header and neighboring control, card grows and output socket shifts to new bounds. Existing numeric, list, bool/text identity, stale modal, color/path/font/multiline, undo, layout and wiring checks passed. Evidence /tmp/am-e21-form-{red,build,tests,green}.log; final native root /tmp/am-filter-graph.ZlPyEZ.
- Remaining E-21: structural chain add/remove/reorder diff, auxiliary revision sync, direct modal button updates and geometry item identity preservation. No claim of zero rebuilds or benchmarked frame-time gains. Linux X11 qualification only. Docs/backlog updated; no install or push.


## 2026-12-11 — E-21 value-only Filter Graph synchronization

- Ranked E-21 first performance slice: retained existing scene, proxies, cards, controls, handles and wires for same-schema checkbox, integer, float, fixed-choice list and single-line text value changes. Compare current native revision and full property metadata/choices before modifying controls; update under QSignalBlocker, store displayed baseline rather than unrounded raw numeric value, preserve revision-guarded write/undo and avoid rewriting unchanged text. Modal color/path/font/multiline commits capture the revision when opened, not when accepted.
- RED on old module: value_edit_identity, undo_redo_identity, integer_edit_identity failed. First GREEN 91/91 native graph checks. Final full 61/61 CTests and 95/95 native OBS graph checks, including edited and neighboring control/proxy identity, undo/redo, repeated return-to-original numeric edit, list/checkbox/text identity, stale modal refusal, dynamic property visibility, all existing native graph wiring, undo and layout checks. Native test exercised real OBS Source Inspector graph and existing native graph coverage, not a synthetic model. Logs /tmp/am-e21-{red,build,tests,green-native,final-build,final-tests,final-native}.log.
- Partial E-21 only: dynamic form/schema changes, modal value changes, auxiliary-supported changed revisions, and structural topology changes retain conservative full rebuild. Per-node structural diff/reflow remains pending; no measured CPU/frame-time speedup claimed. No platform qualification beyond Linux X11. Docs and backlog updated; local checkpoint, no installation or push.


## 2026-12-11 — Enhancement catalog reconciliation, E-51

- Supplied 100-candidate catalog and ranked shortlist reconciled against a7db10e. Durable ranked scope and guardrails in docs/enhancement-backlog.md. Chose E-51 first as bounded recovery improvement. Remaining nine not implemented. Source truncates during E-51; detailed E-22/E-12 specs absent.
- RED checkpoint regression omitted seven stores. GREEN version-2 exact 15-file inventory (original eight + six fixed files + exact collection-scoped MIDI filename shared with MidiManager). Version-1 exact eight-file inventory still accepted, new partial inventories rejected, valid-checksum forged other-collection MIDI and path traversal rejected. Capture/export byte equality verified in real temporary filesystem + Qt native dock fixture. Existing total size caps, private file permissions, no-overwrite export and dock-only restore unchanged.
- Full module build and 61/61 CTests passed. Live OBS checkpoint-dialog and MIDI hardware runtime not requalified; no change to actual config. New bundles are v2 and older plugin versions cannot read them. Docs warn that presets/notes may contain credentials/private data; no claim of scrubbing or full live restore. Logs /tmp/am-e51-{red,green-build,build,tests}.log. Local checkpoint only.


## 2026-12-11 — Targeted audit qualification follow-up

- Built current action-strip.cpp and the full action-strip-test.cpp with GCC AddressSanitizer and UndefinedBehaviorSanitizer, linking existing uninstrumented augmentation dependencies and system Qt. Offscreen fixture passed, including modal context-menu teardown and disabled dock picker. ASan leak detection intentionally disabled for this focused invalid-access test; no claim of whole-plugin sanitizer or all nested-loop permutations.
- Compared disposable native OBS startup/shutdown with identical close probe and system modules, with/without the locally built Aftermarket module. Both exited 0 and reported 2 memory leaks; module lists differ only by aftermarket.so. This establishes the count can occur without Aftermarket, not the source or identity of each allocation or leak-freedom on exercised audio paths. No production modification justified.
- Evidence /tmp/am-strip-sanitize.h9Zzus/result.log and /tmp/am-leak-control.E5DRmf/{control,aftermarket}.log. Action Strip source last changed dd10d0e. Other independent dock-attachment commits remain separate. No install or push.


## 2026-12-11 — Reconcile five-bug native UI audit

- BUG-1: copy Action Strip context-menu target before entering nested event loop, guard adapter lifetime after menu and rename dialogs, use unparented stack menu, guard editor picker continuation. Qt fixture destroys adapter during actual context menu; ASan and all nested teardown permutations not qualified.
- BUG-2: enable/disable idempotent on same bar, clear persisted desired enablement even if live attach unavailable, retain desired flag on failed save in that branch. Settings reconciles immediate editor changes with staged checkbox baseline, preserves independent pending preference and recomputes dirty state. RED duplicate enable regression, GREEN actual model and Settings fixtures.
- BUG-3: clear preview input ownership on reset, focus loss, ungrab and hide. Keep ownership through ordinary eyedropper/Edit transition until release (avoids forwarding unmatched release); initial supplied-style input fixture passed before patch, so defensive hardening, not a reproduced failure. BUG-4: configure dock shortcuts against supplied menu bar even while strip disabled; real Qt Add menu/picker verifies stored mixerDock identity. BUG-5: explicit escaped rich-text span in multiline filter dialog; native fixture verifies literal A & B <1> and actual edit/undo.
- Minor parity: missing hotkeys disabled consistently in overflow and visible buttons; disabled loudness dots stop display polling and restart on enable, retain one final cleared snapshot.
- Final full 61/61 CTests; isolated native spatial 36/36, Settings 18/18, filter graph 88/88, loudness 9/9 on rerun. Initial loudness run 8/9 because true peak -18.987707 dBTP missed existing ±1 dB tolerance around -20 by 0.012293 dB; no threshold relaxation. Both timer checks passed in both runs; rerun -19.503484 dBTP. Native host shutdown reports 2 memory leaks, not attributed or investigated by this slice. Logs /tmp/am-bug-audit-{red,final-build,final-tests,spatial-tools,settings-polish,filter-graph,mixer-loudness,loudness-retry}.log. Linux X11 qualified; no sanitizer or other platform qualification.
- Concurrent unrelated commit fbed998 (shared elapsed-time animation budget) landed during pass; left separate. User guide updated. Local checkpoint only; no install or push.


## 2026-12-11 — Reconcile supplied Aftermarket stub audit

- Reconciled all five findings against checkout 2ce4402, not the packed source snapshot. STUB-01 full workspace restore remains intentionally unavailable: dock-only restoration and recovery exports are documented in docs/dock-layouts.md; do not overwrite live collections/configuration without a separately qualified transactional design. STUB-02 Windows/macOS MIDI and STUB-03 macOS CPU/GPU telemetry remain genuine platform capability gaps, not fake successful implementations. README explicitly scopes MIDI to Linux ALSA; user guide scopes CPU to Linux/Windows and GPU to supported NVML/DRM counters. STUB-04 compact public Qt menu fallback intentionally preserves commands without private ABI assumptions; inspected current build.ninja confirms AFTERMARKET_NATIVE_MENU_COLUMNS=1 on local Qt 6.4.2.
- STUB-05 fixed silent loudness worker startup failure. Shared-in-place launch boundary reports standard exception reason or unknown exception, leaves failed launch unattached, and logs track-specific LOG_WARNING before registering the native audio callback. RED absent launch boundary; GREEN forced std::system_error, unknown exception, and successful real thread launch in mixer-loudness CTest. Full 61/61 CTests and native OBS loudness 7/7 passed (real measured tone, silence on alternate track, return, reset and disable). Native host did not force OS thread exhaustion; failure branch verified by deterministic injected launch in the same helper. No real-time callback changes. Evidence /tmp/am-stub05-{red,green-build,build,tests,native}.log.
- Retained legitimate worker polling and restart-helper wait. No new platform backend or full restore attempted. Existing untracked src/repomix-output.txt is user/audit material and left untouched. Local checkpoint only; no installation or push.


## 2026-12-10 — Connected drawing-layer toggle

- Mat requested connected Private/Live segments and disabled On air while editing Private. Joined palette-aware button faces with zero gap, retained exclusive native button group and keyboard access. Disabled On air retains checked state and explicit PRIVATE · LIVE ON status when ink is broadcasting. Returning to Live enables the control and preserves the prior on/off state, including an empty live layer. Retained existing first-entry auto-enable after scene reset; no rearming on subsequent layer switches. Native hide/scene resets unchanged.
- RED focused regression on initial disabled state and zero-gap geometry. GREEN state preservation (including empty layer), 61/61 CTests and 36/36 native spatial checks including live program pixels, disabled click, and off-state round trip. Inspected actual native screenshots /tmp/am-spatial-tools.k7427z/{private-live-on,live-off}.png; joined segments and grey disabled state legible at 494x36. Linux X11 qualified; other platforms/themes not visually requalified. README and user guide updated. Local checkpoint only; no install or push.


## 2026-12-10 — Icon-only preview drawing tools

- Mat requested familiar paint-program icons instead of text-heavy drawing controls. Cursor, rectangle, arrow, pencil, eyedropper, color swatch, undo and clear are icon-only; accessible names and descriptive tooltips retained. Private, Live, On air and status remain explicit text so broadcast state is unambiguous. Single-row geometry and native editing behavior preserved.
- Palette-aware original glyphs with normal, checked and disabled pixmaps, DPR variants, refresh on theme/palette/screen changes; no external icon dependency. RED old text buttons; GREEN icon and palette-change regression, 61/61 CTests, native spatial 32/32 including actual program pixels. Inspected native screenshot /tmp/am-spatial-tools.1a3m8x/single-row.png: 496x36, readable glyphs and state labels. Linux X11 tested; other window systems and all themes not qualified. Docs updated. Local commit only, not installed or pushed.


## 2026-12-10 — Simplify drawing toolbar per Mat's correction

- Supersedes FP-02 collapse design. Mat pointed out the controls already fit a single row; remove the Draw gate and its Settings toggle, retain the existing above-preview placement and Private/Live naming. All eleven controls plus status share a compact row with theme-owned colors, stable text widths and font-aware minimum sizes; old spatial-tools.ini is ignored, not deleted. Native Edit/Escape preserves committed marks/live output; hiding the native toolbar still resets both layers.
- RED old collapsed toolbar; final 61/61 CTests, native spatial 31/31 and native Settings 18/18. Actual native screenshot /tmp/am-spatial-tools.2dBetd/single-row.png inspected: 557x36, all labels visible. Earlier geometry-only check missed clipped labels; final checks require adequate text/icon widths and status width. Native pixel test samples exact floating-point canvas center, not rounded integer center; actual red private background, green live drag/committed/native-Edit output and air-off red passed.
- Docs updated. Local checkpoint only; no live installation or push of this new correction. Existing OBS X11 qualification scope applies; extremely narrow layouts and other window systems not qualified.


## 2026-12-10 — Cold-start audit closure: native hover fixture correction

- Supersedes earlier FP-01 mixer defect hypothesis. Actual hit-test ancestry and global geometry demonstrated that an unrelated third-party PluginUpdate window covered the mixer in the disposable OBS host, despite --no-updater. The viewport was not proven to belong to Aftermarket. No production stacking change was warranted.
- Native dock hover fixture now dismisses only the exact PluginUpdate window in its own disposable host and verifies actual widgetAt/underMouse plus X11 pointer click opening the real menu on Sources and the visible mixer overflow. Revised probe passed 18/18 both on the current build and previously installed binary, demonstrating the reported failure was not a confirmed product defect. Current run explicitly logged dismissal of the unrelated update dialog. No installed plugin or real user profile changed.
- Final native Settings probe 20/20 passed after FP-02 geometry adjustment; final CTests 61/61 and spatial tools 31/31 from the same build. Evidence /tmp/am-fp01-{hit-path,pointer-final,pointer-baseline}.log and /tmp/am-fp02-{stable-tests,stable-native,final-settings}.log. All ten audit items implemented; relevant Linux X11 host probes qualified. Other platforms remain unqualified; native hover exercised generic mixer fallback, not specialized mixer title accessory (Qt fixture covers specialized selection). No install or push.


## 2026-12-10 — Cold-start review: collapsible drawing controls (FP-02)

- Preview toolbar retains its existing above-preview placement, but drawing controls start collapsed behind Draw. Persist drawing/expanded in spatial-tools.ini, with immediate toggle and staged native Settings → Panels → Preview drawing option. Private replaces Studio in layer labels/status; internal IDs unchanged. Collapse cancels incomplete drawing and returns to native editing, retains marks and live output, indicates LIVE ON on the collapsed button. Entire native toolbar hiding and scene changes still reset. Expansion does not automatically arm drawing or live output.
- RED missing collapsed API; GREEN spatial fixture. Initial real native probe exposed dropped final live stroke when expanded button label changed its width during drawing. Keep expanded label stable; regression asserts preview geometry stable when selecting Live. Final 61/61 CTests, native spatial tools 31/31 (actual rendered private/live output, drag, committed stroke, collapsed live pixels, reopen, detach); native Settings 20/20 before the final expanded-label-only adjustment. Linux X11 qualified; other window systems not requalified.
- README/user guide updated. All ten requested audit features now implemented. FP-01 retains separate pre-existing mixer direct-hit/stacking defect: native hover 15/16, reproduced on installed baseline. Do not declare entire review fully qualified until resolved. No install or push in this slice.


## 2026-12-10 — Cold-start review: configurable dock overflow (FP-01)

- Persist title/hoverRevealOverflow in dock-title-settings.ini, default true to retain Mat's established hover-only choice rather than audit's proposed visible default. Native Settings → Panels → Dock controls stages this preference through Apply/OK. Optional persistent resting presentation uses 55% painter opacity, full visibility on header hover/focus/menu-open; ordinary dock, mixer title and active tab buttons share the policy. Inactive tabs and native fallback controls remain unchanged.
- RED missing setting API, GREEN focused dock-title-icons, motion and native Settings fixtures, full 61/61 CTests. Native OBS Settings 18/18 passed including actual Apply, persistence and non-background resting pixels. Native hover probe initially failed on hidden specialized mixer accessory; installed pre-change binary reproduced failures. Fixture now creates an audio source, selects visible generic fallback when needed, and logs actual cursor hit. Revised probe 15/16 on both pre-change and new binaries: direct mixer fallback button hover fails (widgetAt reports qt_scrollarea_viewport instead of button); header hover, menu open, keyboard focus and title geometry pass. Existing mixer hit-test/stacking issue remains open, not represented as qualified. No production fix attempted without locating the competing viewport. Evidence /tmp/am-fp01-{hover,baseline-hover,baseline-visible,hover-hit,settings,final-tests}.log.
- User guide updated. Remaining FP-02 collapsible drawing toolbar; FP-01 preference implemented and qualified in native Settings, but mixer direct-hit regression remains open. No install or push in this slice.


## 2026-12-10 — Cold-start review: terminology and empty states (FP-10)

- Standardized AudioBus display terminology across Settings, Workspace and routing view. Preserved persisted mixerBackside key and object names for compatibility. Source Inspector empty selection explains native Sources selection and @ Command Center search. Add Source keeps frameless tabs without close icon, with explicit Cancel beside the existing visibility checkbox; Escape and outside-click dismissal remain.
- RED source-picker Cancel and Workspace label regressions; GREEN focused tests, full 61/61 CTests, isolated OBS native popup 14/14 and Command Center 28/28 (empty-state guidance, actual click-to-cancel without source creation, native create, outside-click and nested combo). Linux X11 qualified; other platforms not requalified. User guide updated.
- Remaining FP-01/02. Next configurable dock overflow visibility, retaining hover-only default; then collapsible drawing toolbar preserving current layout and layer behavior. No install or push in this slice.


## 2026-12-10 — Cold-start review: rhythm tools consolidation (FP-09)

- Moved Rhythm Cue Triggers into the existing Aftermarket Tools submenu; removed standalone native Tools registration from RhythmTriggers. Both Command Center and the menu route through the same readiness/safe-mode-gated action and queued dialog open. Retained access without JKPS so existing configurations can be reviewed; no changes to telemetry, rule persistence or dispatch policy.
- RED missing submenu command; GREEN Tools menu ownership, readiness and safe-mode regression plus existing rhythm policy tests. Full 61/61 CTests and isolated native OBS Command Center 27/27 checks passed, including exactly one top-level Aftermarket Tools entry and actual 7x5 rhythm editor opening through both routes. Live JKPS telemetry was not requalified in this navigation-only slice.
- README and user guide updated. Remaining FP-01/02/10. Next terminology and empty-state polish (FP-10), then configurable overflow visibility and collapsible drawing toolbar. No install or push in this slice.


## 2026-12-10 — Cold-start review: Settings and Workspace consistency (FP-08)

- Native Settings Mixer uses a read-only summary and Select sources dialog, with all current/future sources or a searchable exact-name checklist, offline names and refresh. Both editors share native mixer enumeration, list population, checked identity and filter helpers. Native draft holds QStringList directly, never splits display text; picker Cancel preserves draft and native Apply/OK commits. Specific mode requires 1–256 selected names. After successful Apply, source draft/summary reflect saved state.
- Keep Workspace interactive editors and native Settings as global preference home; do not remove existing controls. Separate modern transform styling into explicitly immediate section and clarify immediate toolbar control tooltips. Existing transactional mixer/gradient drafts and native Apply/Cancel semantics retained.
- RED missing native source picker; GREEN focused fixtures plus cancel, comma-containing exact name persistence, and existing Workspace selection tests. Full 61/61 CTests and isolated native OBS Settings 15/15 checks passed, including actual picker and Apply persistence of a comma-containing offline name, and narrow dialog width. Native probe does not establish real audio-source enumeration beyond shared existing discovery helper. User guide updated.
- Remaining FP-01/02/09/10. Next FP-09 rhythm tools menu consolidation; preserve existing shortcuts and native actions. No install or push in this slice.


## 2026-12-10 — Cold-start review: actionable preset and cue errors (FP-05)

- Added optional model error outputs for preset save/rename/remove/import/export and cue add/update; preserved bool/ID semantics and storage formats. Distinguish name/duplicate, missing item, mismatched type, unsupported file, payload limits, read/write failures and export collisions. Native footer displays plain-text errors and stage-specific target/chain/undo failures. Cue editor uses shared model validation, identifies invalid steps and cumulative waits, keeps failed drafts open.
- RED missing error API; GREEN model tests and actual Qt cue editor empty-name warning; full 61/61 CTests and isolated native OBS preset probe 43/43 (duplicate/empty name warnings, incompatible/missing filter plugin warnings, existing save/load/undo/import/export paths). Native cue editor interaction tested via Qt fixture, not OBS-host modal probe. Storage failures identify the operation and likely remedies rather than pretending to diagnose exact OS cause.
- Remaining FP-01/02/08/09/10. Next FP-08 settings consistency, then consolidated rhythm tools and presentation preferences. User guide updated. No install or push in this slice.


## 2026-12-10 — Cold-start review: widget capture feedback (FP-03)

- Pick target displays a theme-palette, non-activating, input-transparent countdown anchored to the OBS main window's screen. Timer remaining time drives the displayed seconds. Banner is removed before widget hit-testing; native menu capture semantics retained. Escape in the OBS application cancels capture and restores Workspace without changing its prior snapshot; reject/destruction cancels timers and removes the application filter and banner.
- RED missing banner regression; GREEN countdown, Escape snapshot preservation, no late capture and reject cleanup. Full 61/61 CTests and native OBS Workspace 14/14 checks including real menu capture, countdown decrement, Escape delivered to open native menu, and no late replacement. User guide updated. Native Linux X11 qualified; Escape is app-local, not a global shortcut. Other window systems not qualified.
- Remaining FP-01/02/05/08/09/10. Next FP-05 specific preset and cue validation errors, followed by settings consistency and configurable presentation polish. No install or push in this slice.


## 2026-12-10 — Cold-start review: Action Strip and Cue Deck (FP-04/07)

- Replaced technical Add menu labels and status slugs with descriptive choices, retained original JSON identities, and added actionable empty-state messages for saved layouts and cues. Shared grouped searchable choice dialog now serves both Action Strip and Cue Deck, including saved layout/cue choices. Duplicate display names get numbered distinctions; selection uses stable identity data rather than display text. Filtering clears invalid selections and confirmation requires a visible actionable item. No execution while authoring.
- RED actual Cue Deck editor failed on old unsearchable picker; GREEN real Qt editor search, hidden-selection rejection, and exact saved hotkey identity without dispatch. Action Strip real Add menu test verified human-readable choices, empty layout guidance and recording-time selection preserving record-time key. Full 61/61 CTests and isolated native OBS Workspace 10/10 regression checks passed. Native probe verifies Workspace integration, not direct hotkey picker interaction; that path is covered by the Qt editor fixtures.
- Remaining FP-01/02/03/05/08/09/10. Next FP-03 capture feedback and cancellation, then specific preset/cue errors. Keep Mat's existing dock hover, toolbar and popup preferences; do not silently reverse them. User guide updated. No install or push in this slice.


## 2026-12-10 — Cold-start UX review (FP-06)

- Reconciled the supplied ten-item cold-start review with current source. Command Center now explains unmatched source/command searches. An unmatched unprefixed source query offers Tab/Enter or activation to switch to command mode without executing a command. Explicit @ and / misses use disabled guidance rows. Read-only property inspection button appears only for valid source results, with clearer wording.
- RED existing command-center fixture failed on absent unprefixed guidance; GREEN normal and small-font variants, full 61/61 CTests, isolated native OBS command-center probe 24/24 including the actual guidance-to-command switch and existing confirmation/inspection paths.
- Remaining review FP-01/02/03/04/05/07/08/09/10. Preserve Mat's intentional hover-only dock affordance, preview toolbar placement and frameless popup choices; make alternative discoverability configurable, do not silently reverse them. Next focused work: readable Action Strip choices/empty states and shared searchable hotkey picker (FP-04/07), then capture feedback, preset/cue validation, native Settings/Workspace consistency and remaining polish. No live installation or push in this slice.


## 2026-12-10 — Pluginarium 0.1.27 integration qualification

- Rebuilt and verified 61/61 Aftermarket CTests and 15/15 native OBS family checks with Pluginarium 0.1.27, including the real Tools shortcut, command palette and native Settings coexistence. Companion retains independent distribution, trust and offline package lifecycle. No source merge.

## 2026-12-10 — Optional Pluginarium navigation

- Keep independent plugin/module/repository ownership; expose its existing Tools explorer via Aftermarket Tools → Plugin Manager and command center. Resolve the stable action identity at use time, require the loaded companion, hide when unavailable or in safe mode, reject duplicate action identities. No package logic, authorization or restart behavior moved.
- RED tools-menu fixture (missing shortcut API); GREEN 61/61 CTests; isolated native OBS family probe 15/15 with Pluginarium and 13/13 without, including actual explorer opens from both shortcuts and native Settings coexistence. Initial command-palette probe timing was unstable; final probe uses a wider window and bounded waits. No install/push or cross-platform qualification.
- Remaining proposed work: Pluginarium enhancement catalog, optional read-only diagnostics, combined distribution and independently qualified guarded restart. No source merge.


## 2026-12-09 — Optional scene-local mixer ordering

- PRISM reference: [PLSMixerOrderHelper](https://github.com/naver/prism-live-studio/blob/master/src/prism-live-studio/PRISMLiveStudio/prism-ui/audio-mixer/PLSAudioMixer.h). Extend the existing native widget/UUID ordering instead of importing another mixer or copying PRISM code. Opt-in Program-scene overrides inherit the existing global order until customized, retain hidden UUID slots, and feed the same AudioBus order provider. Scene changes cancel in-flight drags; collection changes clear scene identity and prevent scene-local edits until resolved. Reset removes only the active scene override; disabling the mode preserves overrides. Bounded atomic JSON persistence, backward-compatible default.
- RED missing scene-context API; GREEN focused Qt fixture including independent scenes, global fallback, context invalidation, restart and reset. Full build and 60/60 CTests passed. New isolated OBS probe 8/8: actual shared audio sources, native menu toggle and drag, Program switches, restored/reset order, unchanged gains; OBS exited 0. See `tests/native/run-mixer-scene-order.sh`. No sustained live-output, Studio Mode, cross-platform or native AudioBus scene-switch qualification. No install or push.


## 2026-12-07 — Tight stacked property captions

- Native responsive forms use 1 px caption/editor spacing with extra padding above subsequent captions and space around packed row dividers. Restore native spacing and margins on mode change. In active Colorway only, stacked numeric pairs omit redundant vertical slider padding (preserve track minimum and horizontal padding); original local stylesheet restored. Graph settings use 1 px internal and 6 px inter-setting spacing.
- RED label gap fixture; GREEN 60/60 final CTests, 14/14 native section checks with actual Colorway caption-to-spin gap 2 px (previous attempt measured 9 px), screenshot inspected. Graph native 87/87 passed before final native-only Colorway slider refinement; graph code unchanged since. Native sessions report two outstanding allocations, pre-existing and undiagnosed. Evidence /tmp/am-caption-spacing-final-full.log, /tmp/am-caption-spacing-colorway-native.log, /tmp/am-caption-spacing-native-graph.log and /tmp/am-section-layout.UdCgoJ/wide.png.

## 2026-12-07 — Shared existing-source snapshots

- Add existing optionally resolves Unscene’s versioned thumbnail service on the GUI thread. Map visible native card names to current source UUIDs, prefer shared cached pixmaps, preserve native card fallback and selection. No additional graphics capture pipeline.
- 60/60 CTests; combined native OBS 6/6 verifies both actual picker pixels, same cached pixmap identity, showing-reference release and unchanged Program. Evidence /tmp/shared-picker-thumb-qualified.log and /tmp/unscene-picker-thumbnails.zwGNI9. Unscene owns output gating; production render overhead not benchmarked.

## 2026-12-06 — Studio/Live layers and color tools

- Separate private Studio and audience-visible Live vectors, selected-layer undo/clear, per-mark colors, native swatch/color chooser, actual rendered-program eyedropper, and independent On air visibility. Live private OBS source occupies a free high output channel, checks ownership and releases only its own channel; Studio never enters the output adapter. Retained hidden Live ink can be restored explicitly. Bounded rasterization on change and interim drag updates every 100 ms; final on release. One-shot GPU pixel copy/readback, no desktop sampling. RED release-only drag, GREEN native OBS probe 23/23 including actual program pixels, occupied channel preservation, color and layer isolation. Evidence /tmp/am-spatial-live-final-native.log, /tmp/am-spatial-tools.FJV29N/obs.log, /tmp/am-spatial-live-final-full.log. Fitted unlocked X11 only; Live and eyedropper unavailable in OBS Studio Mode, SDR sampling only. No encoder/HDR/cross-platform/live latency qualification, no live install or push. Soma/Timeline handoff and distinct native edit modes remain open.

## 2026-12-06 — Native spatial toolbar, private region/arrow/ink slice

- Native context bar gains working Edit/Region/Arrow/Ink, undo/clear, Escape. Exclusive pointer handling, normalized retained marks (128 objects, 1024 freehand points/object), private input-transparent transient Qt layer on X11; fitted unlocked previews only, no duplicate renderer/source/output mutation. Scene/collection/studio and toolbar hiding retire marks. RED missing API, GREEN 59/59 serial CTests and native OBS 9/9 including widget alpha rendering. Evidence /tmp/am-spatial-mode-full.log and /tmp/am-spatial-tools.61JaFj/obs.log. Actual desktop composition, output capture privacy, mixed DPI, cross-platform and latency qualification remain open. Distinct Move/Transform/Crop, text, source IDs, Soma handoff, ghost review, Timeline and explicit broadcast ink not implemented. See docs/spatial-copilot-toolbar.md. No live install or push.

## 2026-12-06 — Native preview editing toolbar / spatial copilot (relocation verified)

- User wants Photoshop-like tools in the existing native source toolbar above the preview, not a second canvas dock. Product direction and cross-project ownership recorded in [spatial-copilot-toolbar.md](docs/spatial-copilot-toolbar.md). Inspected current Aftermarket Panels, local OBS context bar/preview handlers, obs-draw reference and Soma transform/inspection contracts. Native contextContainer reordered in its existing layout on Aftermarket UI activation, reversible on teardown. RED missing API, GREEN 58/58 CTests and isolated native OBS 6/6 checks (above preview, actual widgets, native hide/show, Studio Mode). Evidence /tmp/am-spatial-toolbar-full.log and /tmp/am-source-toolbar.dlBBNS/obs.log. Expanded supplied Sightline competitive blueprint reconciled into private intent, explicit broadcast ink, and agent staging; reuse Sight/Sound/Soma/Timeline rather than duplicate inference. Remaining editing modes, private vector renderer, copilot and motion handoff open; broadcast ink and advanced perception are separate expansion candidates. No live install/push.

## 2026-12-06 — More interface motion, bounded rendering impact

- Native menu rows receive 132 ms leading-edge accents on mouse/keyboard selection, including unruled actions; track only current/previous rows. Hover-revealed dock controls ease in using their existing feedback timer. Tab highlight and mixer flip paint frames bounded to about 30 Hz; hidden gradient targets skipped. Layout animations use separate guard during active/starting/stopping outputs (OBS display resizing acquires draw_info_mutex); paint-only motion remains enabled. Audio-reactive animation samples cached source state and atomic envelope; separate 100 ms GUI maintenance resolves OBS metadata, max four new attachments per tick, no source lookup/attach from visual sample.
- RED ordinary native menu overlay and first-frame/cache audio checks; GREEN 58/58 CTests, native audio 6/6, panels 3/3, mixer flip 10/10. Native panel heartbeat gaps 10/9 ms; flip dispatch 26.7/3.0 ms, each face captured once. All native runs exited 0 and reported two outstanding allocations (undiagnosed). No production GPU render-lag benchmark; neither zero contention nor all other plugins qualified. Evidence /tmp/am-more-motion-{full,native-motion-audio,native-panel-motion,native-mixer-flip}.log.

## 2026-12-06 — Owner-aware window and popup placement

- Audit found parentless HyperDSP/Pluginarium dialog paths and Aftermarket command popup selecting screen from a proposed corner. Application-level ordinary QDialog fallback uses actual parent or recent visible control, sets native transient parent without QObject reparenting, clamps automatic placement to the owner screen; respects explicit moves, popup/projector/fullscreen and emergency recovery. Command popup chooses above/below using launcher screen, floating Sources picker uses dock monitor, theme picker uses combo geometry. Native OS dialogs and separately positioned third-party windows remain outside the fallback.
- RED command bottom edge and orphan transient tests; GREEN 58/58 full serial CTests, native OBS command 22/22 and popup dismissal 12/12, synthetic stacked/negative monitor coordinates. Native runtime single virtual screen, not the actual dual-monitor desktop; command session reported two remaining allocations, undiagnosed. Evidence /tmp/am-placement-{red,full,native-command,native-popup}.log.

## 2026-12-06 — Visible gradient dithering

- User had dithering enabled with 10 px cells, Aurora, 300% titlebar strength, Wisteric Spring. Previous quantizer only distributed one 8-bit channel code, explaining invisible texture. Add independent 1–32 color step (default 8, 1 restores prior rounding), both settings editors and preview; disabled/zero strength unchanged. Quantization bounds preserve 0/255. Larger steps deliberately reduce color levels; no change to text rendering.
- RED three focused tests; GREEN 58/58 serial CTests, 13/13 native settings checks and 31/31 native tab checks on actual user theme; screenshot inspected at step 24, visible ordinary and tabbed headers. Evidence /tmp/am-dither-visible-full.log, /tmp/am-settings-polish.vpjU8W and /tmp/am-tab-title.8szrsq. No live setting edits.

## 2026-12-06 — Dithering physical pixel size

- Independent 1–16 px threshold cell size, default 1; all four patterns, high-DPI physical coordinate tests, exact zero bypass and no gradient/text resampling. Both editors persist `ditherPixelSize`, draft preview responds, live controller invalidates. RED all three focused tests; GREEN 58/58 serial and 12/12 native settings checks on Neumorphic Venusaur. Evidence /tmp/am-dither-pixel-size-full.log and /tmp/am-settings-polish.6OmkN6. Live OBS running; staged latest binary, superseded previous dither stage and isolated profile removed.

## 2026-12-06 — Adjustable gradient dithering

- Dedicated Dithering group in native OBS settings and Workspace: enable, 0–100 strength, ordered Bayer 8/4/2 or deterministic static noise. Defaults preserve prior output exactly; zero bypasses precision path. Shared draft palette preview, strict persisted validation and controller invalidation. No meter/output changes.
- RED 3 focused tests; GREEN all 58 serial CTests, including exact zero/off restoration, bounded one-code rounding, pattern distinction, stable animation-independent pixels, strength response, both editors persistence/reload. Native OBS Neumorphic Venusaur 11/11 settings checks, 1040/780 widths, preview and persisted Apply. Evidence /tmp/am-dither-controls-full.log and /tmp/am-settings-polish.Ws8EUC (logs and screenshots retained, disposable profile removed). Live OBS running; stage only, do not interrupt session.

## 2026-12-06 — Native settings family organization

- Aftermarket dedicated palette-aware navigation glyph, six category glyphs, native spacing, no duplicate heading, separate gradient surface/intensity/palette groups. Shared LLL settings row labeled Live Latent Lab; independent Sight and Sound tabs with model/runtime and resource groups. Palette watcher owned by extension page, local module vtable, no custom icon engine. No preference schema changes.
- RED generic missing icon and Plugins row; GREEN focused tests in all three repos including palette retint. Aftermarket full suite 57/57 serial; earlier parallel surround-controls segfault passed three isolated retries, cause not established. Native Aftermarket 8/8 and combined final modules 9/9 at 1040/780 widths on Neumorphic Venusaur. Native combined exit 0, two remaining allocations reported (not leak-free qualification). Evidence /tmp/am-settings-family.FRoigp, /tmp/am-settings-polish.hlUGk7, /tmp/am-settings-final-serial.log. LLL settings-only qualification does not qualify unrelated current-branch inference changes for desktop installation.

## 2026-12-06 — Clean dock title tabs and stronger gradients

- Remove theme selection underline only on recognized dock title tabs, suppress gradient stripe there (standalone title accents unaffected), replace moving underline animation with fading selected-face illumination. Full active-tab gradient, glyphs, hover menu, reorder and restore remain native. Title strength now 0–300; preserve old 0–200 alpha mapping, above 200 enhance palette saturation and value contrast with existing readable title ink policy. Both settings editors use shared max.
- RED selected magenta underline pixels and rejected 300. GREEN actual Qt no underline, accent-only no layer, full fill, stronger measured chroma at 300 with unchanged slider pixels and exact 200 restore. Full rebuilt CTest 57/57; native OBS on Neumorphic Venusaur 31/31 each in fill (300%, vortex) and no-fill modes, clean exit. Evidence /tmp/am-title-full.log, /tmp/am-tab-title.cTBSoC and /tmp/am-tab-title.XB5umg.

## 2026-12-06 — Optional gradient dithering

- Default-off `gradient.dither` in native OBS Settings and Workspace Gradients. Stable 8x8 physical-pixel ordered rounding of 16-bit linear/conical/spatial brushes; full title tint rounded after blending before native text coverage. Bound raster to 524288 pixels, keep old renderer off; native meters/video untouched. Small translucent accents may lose some effect in final alpha compositing.
- RED invalid setting was accepted. GREEN pixel ramp tile means within .035 code value, uniform exact, HiDPI dimensions, fixed-phase repeatability, real Qt header/slider/progress toggle and exact restore, both settings persistence paths. Full rebuilt CTest 57/57, staged module native settings opening smoke 3/3 (not a native dither-specific visual probe). Evidence /tmp/am-dither-full-ctest.log and /tmp/am-menu-settings.O9jx5N/obs.log. Staged /tmp/am-gradient-dither-stage.YQdgEQ; OBS running, no install or push.

## 2026-12-04 — Streaming RVC diagnostics

- Recognize `lll.sound.stts_rvc_streaming_filter` separately from legacy RVC; read only its versioned status/fault/recovery/pipeline counters, shared explicit recovery gate, distinct 450 ms configured delay. RED real consumer fixture omitted streaming rows; GREEN 57/57 full CTest; recovered Ready remains Ready, malformed/unavailable metrics not zero, wrong legacy proc never called.
- Actual isolated OBS frontend with updated Aftermarket and actual experimental Sound filter plus deterministic RVS1 protocol fixture: 10/10 checks, 200 ms gap, one retry, +1 historical gap delta, zero queue faults and healthy retry disabled. OBS exit 0, five remaining allocations reported (not leak-free; cause not established). Evidence `/tmp/am-stream-rvc-full.log`, `/tmp/am-diagnostics-rvc.veURQZ/obs.log` and `dashboard.png`. Actual native CUDA worker crash recovery separately passed in libobs with one retry and wet output. No install or push.

## 2026-12-04 — RVC pipeline history

- Read optional `sound_rvc_pipeline_faults_v1` only for RVC instances. Show lifetime input overflow/wet underrun/wet overflow/timestamp gap counters, current classified error and separately labeled retained pipeline history. Unknown/malformed/legacy fields do not fabricate zero or a cause; Ready stays Ready.
- RED consumer test missing metrics; GREEN 57/57. Actual isolated OBS GUI with actual Sound filter and protocol-only worker: 10/10 functional checks including initial zero, injected 200 ms gap, recovered Ready, `+1` delta, zero queue faults and healthy retry disabled. GUI exited 0 but reported 2 remaining allocations in both runs, including after explicit fixture teardown; cause not established, not leak-free qualification. Actual CUDA gap test separately passed in libobs, not in GUI. Evidence `/tmp/am-rvc-pipeline-full.log`, `/tmp/am-diagnostics-rvc.iyqLfb/obs.log` and `dashboard.png`.
- Real RVC/Sight mixed CUDA stress exposed one wet underrun, one auto retry and failed strict wet continuity; standalone passed. No deployment or push.

## 2026-12-04 — DAC44 transport history and Longpipe audio pressure diagnostics

- Dashboard consumes three optional read-only procedures: DAC44 four pipeline fault counters and historical classified transport failure (revision, stage, elapsed, bytes, errno, sequence, warm/live), Sight Cutout lifetime audio-pressure skips and per-refresh delta. Historical error remains labeled after recovery; empty/malformed/legacy distinct; no inference or scheduling changes.
- RED actual libobs consumer fixture missing new metrics; GREEN legacy/malformed/empty/recovered cases and full CTest 57/57. Same-process actual OBS frontend with rebuilt Aftermarket, Sound and Sight, real CUDA DAC44 and Longpipe models: confirmed child exit, peer-closure history and four counters shown, deterministic pressure lease produces real skips/delta, release resumes normal cadence. All 13 checks passed twice, OBS exit 0, zero reported leaks; first runner miscounted expected markers and returned failure, fixed and repeated successfully. Logs /tmp/am-diagnostics-pressure.s5uQaK/obs.log and dashboard.png, /tmp/am-pressure-ctest.log. No physical GL performance, sustained naturally triggered pressure with wet audio in same process, installation or push. Reproduction in docs/audio-pressure-diagnostics-qualification.md.

## 2026-12-04 — RVC fault diagnostics

- Optional `sound_rvc_fault_v1` translates known current failed-source codes into bounded dashboard labels for memory headroom, CUDA runtime, initialization, inference, deadlines, transport, spawn/exit/signal, rejected/malformed reply and configuration. Missing/unknown fields do not invent a cause. No change to retry policy or other producers.
- RED real Qt/libobs consumer fixture; GREEN full 57/57 tests. Actual Sound module and new helper distinguish low-headroom and missing-model failures; five isolated spawn/exit tests passed. Positive real recovery under changing GPU load reported pipeline fault, seven hops, one auto retry, failed wet tail; sustained mixed-load reliability remains unresolved. Real producer/consumer GUI pairing for new labels not rerun. Logs `/tmp/am-rvc-fault-full.log`, `/tmp/lll-rvc-fault-tests.PhI1wx/`. No installation/push.

## 2026-12-04 — Native diffusion recovery coverage and real combined dashboard

- Added live diffusion status rows and enabled optional confirmed recovery for native generator/live filters via the versioned procedure; legacy unavailable remains supported. Extended native consumer fixture to assert real shape and confirmed request policy. Rebuilt module; 57/57 CTests passed.
- Added `tests/native/run-inference-recovery-dashboard.sh` with a real isolated OBS 32.2.0 GUI and actual Sight/Sound/Aftermarket development modules. Missing model aliases fail, actual dashboard displays both errors, repairs private aliases without changing settings, both selected retry buttons schedule recovery, tracker produces actual MediaPipe CPU inference and DDSP ready, healthy retry disabled. Nine checks passed, OBS exit 0, zero reported memory leaks. Screenshot/log `/tmp/am-inference-recovery.N7GU3L/`. Unrelated system module/isolated window-manager warnings existed (backgroundremoval ORT mismatch); not changed. DDSP wet audio verified separately. This is representative combined UI recovery, not all backends simultaneously. RVC wet-tail recovery still failed separate qualification; no claim of release readiness. No install/push.

## 2026-12-04 — Explicit inference recovery controls

- Existing diagnostics table now offers Retry selected model for eligible failed native tracking and Sound codec/DDSP/RVC instances. Selection follows weak source identity, not row index or source name. Only reviewed IDs and versioned recovery procedure; revalidate enabled/removed state, revision and confirmation requirement immediately before action. Interrupted RTMW requires explicit modal confirmation; cancellation, stale revision and unsupported producer rejected. Accepted is queued, not ready. Read-only sampling remains unchanged; diffusion recovery still manual.
- RED dashboard fixture compile failed before recovery capability; GREEN native Qt tests cover actual button, allowed/unknown ID, stale revision, confirm/cancel. Rebuilt module; full 57/57 tests passed. Sight commit 30b8475 passed both real GPU tracker tests and seeded-marker isolated OBS actual 133-point retry; Sound commit e028b84 passed real DAC/DAC44 native helper termination/recovery and aligned dry timing. DDSP/RVC compile only. No combined installed GUI/producer test or full Sight/Sound suite. No install/push. Logs /tmp/am-recovery-{red,final-build,final-focused,full}.log. Unrelated generated cache preserved.

## 2026-12-04 — Sight and Sound inference diagnostics

- Extended existing modeless diagnostics dashboard with visible Status column, optional Sight worker status (phase, backend, health, last latency, load error, model-epoch successes/failures), generator context status, Sound DAC/DAC44 admission/readiness and hop counts, DDSP/RVC processing and recovery counters. Known versioned read-only procedures only; no required plugin dependency, no new sampling when closed, missing/malformed telemetry unavailable. Copy report includes values and deltas. Does not clear crash markers or retry a source; reset detection is best effort. Native live diffusion and other Sound backends not yet included.
- RED both libobs fixture and Qt dashboard tests failed; GREEN both passed, actual Aftermarket module rebuilt, full 57/57 CTest passed after final edits. Sight producer 80b933e independently built and passed real unified tracking CPU/GPU/off snapshots in isolated OBS. Combined installed GUI and actual Sound producer not yet qualified together; Sound contracts already exist. No installation or push. Logs /tmp/am-inference-{red,green,final-build,final-ctest}.log. Unrelated generated pycache left untouched.

## 2026-12-04 — Sight Longpipe admission diagnostics

- Added optional read-only Sight Cutout metrics to the existing plugin diagnostics dashboard: completed CUDA warps, CPU warps, and reported VRAM admission denials. Uses the producer's versioned per-source procedure sight_longpipe_warp_stats_v1; no hard dependency, render-thread calls, or GPU sampling added. Older producers remain unavailable; older sidecars cannot identify specific denials.
- RED consumer fixture failed because the known cutout source was omitted; GREEN native libobs consumer fixture verifies valid, missing, and malformed counters; rebuilt actual Aftermarket module; full 57/57 CTest passed after final edit. Sight producer commit 1cd3114 independently passed actual CUDA dual-filter OBS normal/forced-pressure probes with precise counters. Combined actual GUI + updated producer not yet exercised. Logs /tmp/am-warp-telemetry-final-{build,ctest}.log. No installation or push.

## 2026-12-04 — Documentation and synchronization checkpoint

- Reconciled README, user guide, CI guide and project summary with the
  graph, diagnostics and Qt Commander checkpoints. Fresh run of the
  existing local build: 57/57 CTests passed; README links, link-checker
  test, Python/JSON probe syntax and whitespace checks passed. No rebuild
  or installation in this documentation pass.

## 2026-12-03 — Qt Commander native interaction qualification

- External Qt Commander 0.10.2 / revision 9f5c02ba, isolated uv environment
  and matching Qt 6.4.2 runtime: 220 Python tests, linked native MCP smoke,
  isolated OBS 32.2.0 dock queries. Development-only; no bundled dependency
  or live-session attachment.
- Aftermarket probe progression: 211c756 responsive launcher; 9f59566
  synthetic graph and Sources header; 00ba1d1 independent floating graph
  sizes 540/400/300/220/540 px; 64143cc real wire/grip reorder with two
  native filters; 32a5db6 native Edit undo/redo, output-to-output and
  self-wire rejection, persisted free drag/reset. Final run passed both
  Neumorphic Dark Horizon and Rosé Pine Dawn Love in isolated profiles.
  The free position (650, 118) was stored for the Cool node in both
  themes; reset cleared it and native order remained unchanged.
- Tested installed graph-era binary matching staged 00ab46f SHA256
  fe349f7244b8335d1fa7493343d9850cdc7f7a59d943f10d606d7721ae6f7ca0,
  not the later diagnostics build. Evidence /tmp/qtc-layout-kknl9jnd/
  (graph-order.json, geometry, screenshots and OBS logs).
  No production edits, rebuild or installation during this series.
- Qt Commander lacks direct QGraphicsItem addressing; port detection
  uses qualified fixture pixels and private Xvfb XTEST input. Wait for
  the inspector's 750 ms native refresh after undo/redo. Remaining
  bridge-specific checks: text clipping, hover animation, restart
  persistence, mixed-media rejection. Preserve existing C++ coverage.
  See docs/ci.md for setup and scope.

## 2026-12-03 — Graph minimap and persistent node accents

- Shared lightweight QWidget minimap draws existing node/anchor rectangles, selected/bypassed state and viewport bounds, zoom readout, click/drag navigation, no scene render or GPU readback. Native Map toggle and both hosts canvas context menu, hidden on narrow viewports; opt-in per view. Node title context color picker/reset, local source/filter UUID accent record independent of orientation and native settings, reads latest store before update and refreshes other visible graph hosts on existing metadata poll. Context7 Qt QGraphicsView mapping/centering docs consulted. RED old module lacks minimap and color actions; GREEN real native tests cover click navigation/toggle, free title movement preserving order, confirmation cancellation/removal and undo, color persistence, orientation and view reopen/reset without native settings changes. Final staged 38/38 dark and 38/38 actual Colorway Neumorphic RosePineDawn Love, 82/82 existing graph, 55/55 CTest. Stage /tmp/aftermarket-graph-minimap-stage.9yQXYQ/bin/64bit/aftermarket.so SHA256 fe349f7244b8335d1fa7493343d9850cdc7f7a59d943f10d606d7721ae6f7ca0. Evidence /tmp/am-minimap-*.log and /tmp/am-nodecolor-*.log. Screenshot docs/screenshots/2026-12-03/native-filter-graph-minimap-accent.png. OBS closed; no install/push. Minimap drag uses same navigation path as click but dedicated continuous-drag/narrow and restart accent tests not run. Companion adapter, cross-platform and live-session checks pending for this checkpoint. Next: moving actual card preview with live wire geometry (rather than placement ghost), responsive toolbar and picker polish, optional graph groups.

## 2026-12-03 — ComfyUI-style title drag and searchable node picker

- Shared FilterGraphView title hit-testing via QGraphicsProxyWidget::subWidgetRect; direct title drag uses existing guarded reorder/free-placement path and preserves property editor interactions. Canvas/title context menus and modeless searchable compatible-filter picker; native Add button and both graph hosts use guarded callbacks; search by name/ID, Enter adds with native history. Context7 Qt docs /websites/doc_qt_io_qt-6 consulted for graphics view mapping/context menu and proxy geometry. RED five missing interactions; GREEN 26/26 native-window checks including real title reorder/undo, context menu, search/Enter add; staged 26/26, ordinary graph 82/82, CTest 55/55. Stage /tmp/aftermarket-graph-ux-stage.xp24A3/bin/64bit/aftermarket.so SHA256 648a4a0755091a9269fbcbb685d130701fbbccacb1f094338ef69f4d202380d5. Evidence /tmp/am-graph-ux-*.log. Runner now execs private snapshot of script/probe and centralizes isolated Xvfb launch; probe refuses non-isolated profile. All subsequent runs closed normally; no install/push. Free-title drag uses same tested grip path but dedicated free-title and node-menu removal probes pending; minimap/colors, auxiliary companion regression and cross-platform qualification remain follow-ups.

## 2026-12-03 — ComfyUI-inspired graph presentation

- Referenced local ComfyUI frontend 1.52.7 source-map NodeHeader.vue and LGraphNode.vue for layout cues, independently implemented native Qt rounded surfaces, tint, outline, labeled horizontal I/O, semantic cyan/video and amber/audio 12px sockets, directional Bézier curves, compact aligned fields and two-row native dialog toolbar. Explicit palette-derived foregrounds repair inherited QSS contrast on palette changes. RED prior build missing five visual checks; GREEN 21/21 native-window dark, 21/21 actual Colorway Neumorphic Rosé Pine Dawn Love, staged 21/21; frozen runner staged graph 82/82, HyperShaderFX 12/12 and HyperDSP standalone 10/10 (render/audio verified), CTest 55/55. Stage /tmp/aftermarket-graph-polish-stage.OuryZR/bin/64bit/aftermarket.so SHA256 6cf9d62bbd07742d9b8699b0f63367bcabf1e9830fa31b8bb1ed78616b256318. Evidence /tmp/am-graph-style-*.log. No install/push in this slice. Builder and restart-specific probes not repeated.
- Safety incident: edited a shell probe while it was finishing; shifted shell read resumed an unintended OBS process with normal HOME on display :0. Identified process parent, closed own spawned session normally, invalidated that test, used frozen copy of script/probe for subsequent staged checks. OBS auto-saved scene collection; source UUID membership/order unchanged, four source fields differed. Preserved before/after outside plugin paths and restored exact pre-launch scene JSON bytes from timestamp-verified backup; other profile/plugin startup/shutdown writes were observed and not reconstructed. Recovery copies local owner-only under ~/.local/state/aftermarket-install-backups/20261203-graph-probe-profile-recovery. Do not edit executing runner files; use immutable copies per test batch. OBS closed after recovery.

## 2026-12-03 — Native Filters graph installation and documentation

- Installed the verified ec6b4d5 staged module while OBS was closed, preserving the prior plugin outside the search path. Installed SHA256 5f33bcaa9f9b394aa8443cc408a5463cfdbf97eee3eb38a77d7a9cb5e259cc4b; all staged files compared byte-for-byte and ldd has no missing dependencies. Backup ~/.local/state/aftermarket-install-backups/20261203-172053-ec6b4d5. README now prioritizes the native Filters graph, with actual isolated screenshot; user guide covers both hosts, controls, typed and auxiliary ports, undo and limits; CI guide includes reproducible probes and latest confirmed hosted run 47220549949 (all eight platform/SDK jobs passed at 6a91b82, not the later adapter). Meristem project summary refreshed. Relative link checker and its test passed. OBS not relaunched; native-window live-session acceptance and previously unexplained isolated libobs worker crash remain open.

## 2026-12-03 — Graph mode in native OBS Filters window

- Implemented native OBSBasicFilters List/Graph switch, sharing FilterGraphView and saved layouts with the Source Inspector. Bound dialog identity through localized title, native row parents, pinned UUID and collection guard; graph mode preserves native widget/action state and restores original list, preview, properties, presets and defaults. Horizontal default, full-width canvas, add/remove and node Native Filters button selects target then returns to List. Native property reload flushes pending history; avoid stale raw child iteration (isolated crash reproduced/backtrace fixed). RED missing window switch. GREEN 15/15 real OBS checks, including native owner vs scene selection, inline edit, bypass, selected native return, wire/undo, add/undo, external remove, other empty source; staged retry 15/15, 81/81 ordinary graph, 41/41 native presets, 55/55 CTest. One initial staged run had a libobs worker SIGSEGV before switch check, main thread in obs-websocket signal handler; root cause not established, retry passed. Stage /tmp/aftermarket-native-window-stage.kFJ9YR/bin/64bit/aftermarket.so SHA256 5f33bcaa9f9b394aa8443cc408a5463cfdbf97eee3eb38a77d7a9cb5e259cc4b. Screenshot /tmp/am-filter-graph.I2kUwl/native-graph.png; evidence /tmp/am-native-window-*.log. Live OBS PID 2433281 untouched; no install or push. Native remove confirmation, multi-window shared-layout concurrent editing, emergency recovery, non-Linux and live session acceptance remain follow-up qualification. Sight/Timeline integration remains pending.

## 2026-12-03 — Effect Builder sidechain checkpoint

- Recovered the uncommitted Effect Builder adapter, reviewed the complete diff and previous RED/GREEN logs, and independently reran the ordinary native graph regression on the staged binary. Schema-1 source-11 routes expose destination-macro sockets; retargeting goes through HyperDSP patch guard and validated apply, removing a route is explicit and native undo restores exact graph JSON. Stale/rejected drafts and crossfade guards are preserved. Actual staged audio RMS 0.282843 → 0.141756; 11/11 builder, 10/10 standalone sidechain, 12/12 shader, 55/55 CTest (prior run); fresh 81/81 staged native graph regression. Stage /tmp/aftermarket-builder-side-stage.dIwovR/bin/64bit/aftermarket.so SHA256 c56cdc3ce843fb7069f4251dd9674653ab3595b7ffa760a1ede48b6dc8620d7d. Evidence /tmp/am-builder-side-*.log. No live installation/push in this checkpoint. Existing source graph routes only; create new macros/routes in Builder.
- Sight next: HyperShaderFX depth and matte already consume same-parent unique enabled upstream analysis-only Sight producers via hs_sight_map_producer; they are not arbitrary source-UUID texture bindings. Unknown or coordinate-changing filters are barriers, and asserted preserving HyperShader nodes have an explicit proc contract. Expose actual dependency edges using owning-plugin resolver metadata rather than duplicating render-path rules or pretending any cross-source map is wireable. Tracking channels are a separate named discovery contract with ambiguity/freshness checks. Timeline control connections remain outstanding.

## 2026-12-03 — HyperDSP sidechain sockets

- Shared-route Dynamics, Color, Time, Space, Spectral and Formant expose audio-peak auxiliary ports for configured source-11 routes, labeled with actual destination. Typed external audio cards, compatible highlighting, UUID bindings, guarded drop, disconnect clears source only (preserves route), exact undo/redo. New connections exclude parent, disabled/removed/non-input and filtered/dependent providers; passive capture/mute/stale behavior owned by HyperDSP. RED missing socket checks and unchanged RMS; GREEN actual installed HyperDSP Dynamics PCM: dry 0.282843, wired 0.141419, undo restores; 10/10 native sidechain checks on build and staged module. Staged shader regression 12/12, ordinary graph 81/81, CTest 55/55. Stage /tmp/aftermarket-graph-sidechain-stage.luB2oH/bin/64bit/aftermarket.so SHA256 72f2c67d9c4c0c4c7ea51acfe8b7483c4b527e64c97413a104643d15eec4c3bd. Evidence /tmp/am-side-*.log. OBS PID 980763 running; no install/restart/push. HyperDSP checkout had unrelated work; not edited. Only Dynamics exercised through real audio this pass; other five use same verified shared property schema. Remaining: HyperDSP Effect Builder graph route adapter with validated apply and guarded history, Sight and Timeline signals, cross-platform testing.

## 2026-12-03 — HyperShaderFX auxiliary texture socket adapter

- Native shader-declared channel groups now expose live texture inputs (even collapsed); eligible external video source cards, UUID-bound dashed wires, compatibility highlights and disconnect controls. Adapter uses the actual HyperShaderFX picker and channel mode/name/UUID contract; only enabled/showing unfiltered known leaf video providers, excludes filtered parent, scenes/groups and arbitrary plugin inputs; checks eligibility and settings revision on drop. No forced activation or branch processing. RED six missing behaviors on prior build; corrected isolated shader asset symlink rejection by copying assets, then GREEN 12/12 real installed HyperShaderFX + Aftermarket integration including actual rendered pixels, exact undo/disconnect frames, stale filtered-source rejection, reappearance and shader switch. Staged module 12/12 plus 81/81 ordinary graph checks, CTest 55/55. Stage /tmp/aftermarket-graph-aux-stage.afBrQG/bin/64bit/aftermarket.so SHA256 2384337b1024cdfd48fc135d9cb9d2420e7a99e076ea4a9ca50290089edf9927. Screenshot /tmp/am-filter-graph.lkiF6O/auxiliary.png; evidence /tmp/am-aux-*.log. OBS PID 980763 running; no install, restart or push. HyperShaderFX repository unchanged. Limits: no arbitrary intermediate texture ports, adapter restricts new connections at drop (existing bindings preserved, runtime capture safeguards remain owned by HyperShaderFX), no cross-platform/hardware GPU qualification. Next: explicit HyperDSP sidechain contract, Sight mask/depth and Timeline control integration; richer dependency lifecycle validation.

## 2026-12-03 — Dynamic native media ports and specialized property pickers

- Source/filter audio/video flags now generate distinct matching chain lanes and sockets; audio-only and video-only nodes omit the other lane. Port drags highlight valid insertion targets and dim incompatible direction/media/category/self/no-op targets; native order and guarded undo remain authoritative, dual-media reorder moves the whole filter. Added native file/directory and font pickers with guarded settings/undo; save-file mode implemented but not separately exercised. RED missing picker and socket behavior, GREEN 81/81 actual isolated OBS checks, staged module 81/81 and 55/55 CTest. Two-process restart probe passed all 3 checks including persisted source/filter UUIDs and node position. Stage /tmp/aftermarket-graph-typed-stage.GE0o1x/bin/64bit/aftermarket.so SHA256 8f02d28f65c5eeadf1c09b9e63d3c8aab0cc75ee2ad214f0fd455e4dfe60e84d. Logs /tmp/am-graph-typed-*.log and /tmp/am-graph-restart.log. Live OBS PID 980763 remains running; no install, restart or push. Native AV sockets are not arbitrary plugin input/output schemas: next implement explicit HyperShaderFX texture and HyperDSP sidechain adapters with owning-plugin contracts and cycle guards; editable lists and non-Linux testing remain.

## 2026-12-03 — Tidy graph and multiline property editor

- Explicit Tidy in Free mode separates overlapping cards, prioritizes saved positions, moves conflicting cards perpendicular to flow, preserves native filter order and atomically saves repaired geometry. Multiline OBS text properties now open a native Qt plain-text editor with guarded commit/undo; password properties remain native-dialog-only. RED six missing checks; GREEN 65/65 isolated OBS checks (including native-rewire overlap and persisted repair, multiline setting and undo), 55/55 CTest, staged module 65/65. Stage /tmp/aftermarket-graph-tidy-stage.oF9blT/bin/64bit/aftermarket.so SHA256 dacc0f6963133d8ab83a8e4aca744a1695e409a4147625bdffacd58313fe26ec. Logs /tmp/am-graph-tidy-*.log. User OBS PID 980763 still running; no installation or push. Remaining: native path/file and other specialized property types, full-restart persistence, non-Linux qualification.

## 2026-12-03 — Graph overview, focus and overlap-safe placement

- Added whole-graph fit, selected-node focus, middle-button panning, read-only overview below 0.5 zoom with double-click to focus, adaptive grid density, compact two-row toolbar, source viewport reset, and overlap rejection for manual placement including endpoint cards. RED on old module; fixed newly exposed stale scroll position during source switches; GREEN 59/59 actual isolated OBS interactions and 55/55 CTest, staged module 59/59. Staged /tmp/aftermarket-graph-nav-stage.SQ3xzW/bin/64bit/aftermarket.so SHA256 bf610bbe859bbcc8b3681b4e121fc81998d659b4642663f718b41e6ea72f168a. Logs /tmp/am-graph-nav-*.log. Live OBS PID 980763 remains running, no installation, no push. Direct overlap drops are rejected; existing overlaps caused by expansion or native reorder still require manual reposition or reset. Remaining: explicit overlap repair, specialized inline properties, full-restart persistence and cross-platform qualification.

## 2026-12-03 — Free graph placement and saved layouts

- Pushed five prior commits through 4a28c65 to origin/main; verified remote hash 4a28c65e83f3f3dc4ce7346308d9c6b0ce2ed20e after initial transport timeout. Free mode moves a node visually by its grip, with an outline preview; native processing order unchanged, port rewires still work and preserve positions. Owner-only atomic per-source UUID and orientation layout store, reset and automatic mode; source/output anchors automatic. RED six missing layout checks; GREEN 51/51 native graph checks including on-disk state, source isolation/restore and rewiring, 55/55 CTest, staged module 51/51. Screenshot /tmp/am-filter-graph.gOjlGy/graph-free.png. Staged /tmp/aftermarket-graph-layout-stage.UCyYrQ/bin/64bit/aftermarket.so SHA256 c072e7144fe1a3450b4970901fd22340a268c228f5ac735776d9098a6b116326. Logs /tmp/am-graph-layout-*.log. User OBS PID 980763 still running; no live install. Free positions require Free mode; overlaps may need manual adjustment, full restart and non-Linux qualification not yet exercised.

## 2026-12-03 — Native filter graph port wiring

- Interactive port-to-port gestures in either direction, source and terminal anchors, live curved preview with valid insertion indication, same-direction/self/no-op/category/stale refusal, and Escape/hide cancellation. Existing native reorder and undo remain authoritative; no branch processing. RED 7 missing port checks on previous module; GREEN 39/39 actual isolated OBS checks, including mixed native sync/async filters and endpoints, 55/55 CTest. Staged module 39/39; /tmp/aftermarket-graph-port-stage.wfYzfy/bin/64bit/aftermarket.so SHA256 f3572c90916db1f6f4561031fd2ac33cacc1a271c236048d922825f95fa9e8e2. Logs /tmp/am-graph-port-*.log. OBS PID 980763 still running; installation not performed, no push. Next: independent visual node placement/layout reset and persistence (separate from native order), larger-chain panning and additional property types; cross-platform qualification remains open.

## 2026-12-02 — Filter graph drag ordering and colors

- Native node grips and drop insertion indicators commit one category-safe OBS reorder with undo; concurrent chain changes refuse stale drops. Inline color/alpha swatches and Qt picker use OBS ABGR settings, exact undo and cancellation. RED 5 missing checks; GREEN 27/27 native graph including stale drop and cancel; staged module 27/27 and full CTest 55/55. Evidence /tmp/am-graph-drag-*.log, actual horizontal screenshot /tmp/am-filter-graph.Sdzhdk/graph-horizontal.png. Staged module /tmp/aftermarket-graph-drag-stage.QSP0Hj/bin/64bit/aftermarket.so SHA256 11503acd5904d5a1f6eb70a30d6130b768c2f78613958391d2ff307095b0737f. OBS PID 980763 still running; no install, restart or push. Remaining: port-based rewiring/free placement if desired, richer specialized property widgets, mixed category and non-Linux native interaction qualification.

## 2026-12-02 — Native inline filter graph

- c216c27: alternate Source Inspector graph with real Qt node-face bool/int/float/text/fixed-choice settings, dynamic groups, bypass, native add/remove/reorder/undo, horizontal/vertical canvas, zoom/pan, reload, native dialog fallback. RED on prior module; 20/20 native graph checks and 39/39 existing inspector regression, 55/55 CTest. Graph screenshot /tmp/am-filter-graph.DahkoY/graph-horizontal.png. Build staged at /tmp/aftermarket-filter-graph-stage.oA1OQN; staged module passed 20/20 isolated OBS graph checks. User OBS PID 980763 was running, so no live install/restart/push. Remaining: actual wire/node drag reorder, richer complex property widgets and cross-platform checks. Existing untracked .github/scripts/__pycache__/ untouched.

## Shared perceptual SDR color

Adopted exact obs-plugin 9917973 color header and Qt adapter.
Material pigment repair now follows an OKLab hue-preserving path
toward the contrast pole with gamut fitting and actual 8-bit
contrast checks. Existing passing ink, polarity, gradients and
animation preserved. AudioBus shares contrast math without changing
its palette policy. RED saturated blue hue drift; GREEN independent
OKLab hue regression, contrast across light/dark/mid-tone surfaces
and painted controls. Focused 3/3, full CTest 53/53, module build
and temporary staged install pass. Actual isolated OBS 32.2.0
Colorway Fluffy Dark full Aurora title-gradient 12/12, exit 0.
Evidence /tmp/am-title-gradient.TA2QNt/obs.log and
/tmp/am-perceptual-{red,green,full-test,native}.log.
No live install, push, GPU shader, or performance claim; added
gamut fitting is limited to failing pigments. Existing untracked
Python bytecode preserved.


## Optional atkAudio editor interoperability

Added explicit per-instance Command Center access to PluginHost2, PluginHost,
DeviceIo and DeviceIo2 editor-open OBS property buttons. Existing declared
source actions remain independent. Exact attached-filter identity, collection,
property type, visibility and enabled state are revalidated before dispatch;
arbitrary property buttons are not exposed. No required module, JUCE,
upstream code or audio path changes. RED/GREEN regression uses actual libobs
button2 fixture. Native Linux OBS 32.2.0 + installed atkAudio 0.36.1 probe
verified 6/6 checks, including an actual PluginHost2 X11 editor window and
declining confirmation. Other companion editors and releases are not yet
runtime-qualified. Runner: tests/native/run-atkaudio.sh. HyperDSP retains
native DSP, graph, clock sync and LADSPA; use existing optional host and
ordinary OBS routing for complementary formats.

## Shared inspector — inline transform editing

Uses Unscene’s pinned shared transform form with independent preset storage,
selection and native undo. Unlocked top-level items get a compact optional
editor, staged precision-preserving values, explicit Apply/Discard, original
collection/selection and expected-transform checks. Existing preset format
and immediate load behavior remain unchanged. RED native probe failed before
implementation; GREEN full build, 52/52 CTests and 39/39 isolated native OBS
checks including stale draft and selection refusal. Native filter probe now
waits for the real asynchronous list refresh rather than assuming timer
scheduling. Shared file provenance and sync script recorded. Embedded native
source/filter property editors, shared filter mutations, usage and presets
remain follow-on work; no cross-plugin runtime dependency.

## November 30 README showcase

Refreshed the README from the isolated OBS 32.2.0 screenshot session,
using Colorway Neumorphic Rosé Pine Love and Bricolage Grotesque. Curated
52 screenshots in docs/screenshots/2026-11-30; old evidence remains intact.
Native track/preview crops omit local device labels and path controls.
Added group/undo, property inspection, health reminder and texture coverage.
Verified published CI revision 169323d: all eight build matrix jobs passed;
local later commits remain distinct. Both Markdown link checks and the
link-checker unit test passed; no runtime changes.

## Mixer group command discovery

Single descriptor table drives mixer menu and Command Center; confirmed
commands resolve current collection/group membership digest before changing
audio. No WebSocket vendor registry yet. RED missing command discovery;
GREEN 26/26 native group/adjustment/command checks, 50/50 CTest.
Evidence /tmp/am-group-command-green.log and /tmp/am-group-command-full.log.
Installed with rollback.

## Native mixer adjustment history

Coalesced pan/sync drag history with exact native values, UUID and
collection guards, stale replay refusal. RED actual OBS sync undo failure;
GREEN 21/21 native group and adjustment checks, 50/50 CTest.
Evidence /tmp/am-gesture-red2.log, /tmp/am-gesture-native.log,
/tmp/am-gesture-full2.log. Installed with rollback.

## Optional live microphone reminder

Global Mic/Aux slots 3–6, enabled routed inputs only, streaming or
unpaused recording, amber warning, immediate recovery, default off.
Native settings persistence and rendered warnings passed 17/17 checks;
50/50 CTest including opt-in/output gating. Live stream/record capture
was not initiated by the native probe. Installed with rollback.

## 2026-11-29 StreamUP-inspired improvements, independently designed
- 5a02a57: recording disk sampling on existing worker, profile-aware.
- 99142c6: amber/red semantic alert colors, prioritized output impairment,
  adjustable recording disk threshold; installed, 50/50 CTest, 15/15 native.
- Mixer groups: per-collection atomic JSON, UUID members, explicit mute/unmute,
  relative 3 dB gain changes, OBS undo/redo with stale-value preflight.
  RED /tmp/am-groups-red.log; GREEN /tmp/am-groups-green.log (12/12 native).
  No second audio engine or StreamUP naming/code. Group-level actions only;
  continuous linked faders, PFL, individual pan/sync undo, shared command
  discovery, safe import and adjustment layers remain separate work.

## Native surface texture overrides (2026-11-29)

Theme-agnostic opt-in marker contract, Colorway independently defines nine
surface roles. SurfaceTextures validates local single-ink SVG geometry,
scales explicit fill alpha, recolors, rasterizes and composes up to three
layers at bounded seamless dimensions; Qt renders cached static PNG tiles.
Only marked background-image values in resolved QSS are replaced. No
original asset or theme mutation. Inherit/none/custom, persistent rules.json
with conflict detection, safe-mode teardown and theme-change reapplication.
SurfaceTextureEditor in native Aftermarket Appearance, conditional detection,
live tile preview, add/remove/reorder layers, strength/scale/quarter-turn/ink,
native Apply/Cancel/OK. Missing assets on runtime theme switch inherit.
RED/green renderer and settings tests; 50/50 CTest; isolated OBS native
7/7 checks with actual Neumorphic 90s Anime at density -2 and 24 patterns.
Evidence /tmp/am-surface-native.1nTfi9/editor.png, applied.png and obs.log.
No arbitrary rotation, arbitrary SVG imports, unmarked selectors or
per-theme-specific override profiles; 512px tile limit is explicit.


## 2026-11-29 Independent gradient intensity controls

Add persisted titlebarStrength (0–200%, default 100 = original .22
wash, max .44) and accentStrength (0–100%, default 100 = original
opaque accent). Both OBS Settings > Aftermarket > Gradients and the
inspector support independent editing and validation. Full headers
and dock title tabs use the titlebar setting; underline accents,
sliders, progress and gain rings use the accent setting. Zero removes
the relevant overlay; gain knobs retain a solid theme value arc,
native/integrated meter colors remain independent, and zero-strength
non-knob layers no longer animate. Existing settings retain their
appearance, with no Colorway stylesheet or geometry changes.
RED missing settings/behavior; GREEN 49/49 CTests and full build.
Qt pixel checks confirm strength independence, original default,
zero restoration, stronger header and untouched native title ink.
Native OBS full-header nebula and underline flow probes passed
12 checks each, including persisted strength updates and removal at
zero; /tmp/am-strength-native-header.log and
/tmp/am-strength-native-accent.log. Strong tint is capped at .44
but actual contrast on arbitrary palettes and all gradient phases
has not been exhaustively measured. No production install or push.


## 2026-11-29 Command-field performance alerts

Add persisted CommandField placement (3) as default for new settings,
retain saved 0/1/2 choices. Attach the existing clickable warning button
inside the read-only launcher, reserve only trailing text margins, use
icon-only on tight widths, restore margins on recovery, and fall back to
status bar when launcher is hidden. Explicit detach before command center
destruction. Existing details popup and policy unchanged. User currently
has placement=1; not migrated or changed in production. Focused Qt test
covers active alert geometry, click/details, width, fallback and recovery.
Full 49/49 CTests and 12/12 isolated native OBS health checks pass.
Native sample healthy; active-alert appearance verified in Qt fixture
rather than actual overloaded OBS. Evidence /tmp/am-command-health-full.log
and /tmp/am-command-health-native.log. No install/restart/push.


## 2026-11-29 Mixer orientation title restoration

Native OBS reuses VolumeName while rebuilding the orientation layout
and destroying the owned adjustment strip. Old row cleanup previously
ran only on changed source UUID, so a reused title could keep the
34px fixed height and aftermarket-two-line-title after switching.
Restore the old row before replacing it when controls disappear;
explicitly gate column layout on the native horizontal host.
RED real OBS Macchiato Rosewater probe showed all three reused titles
still fixed 34px and two-line after the native action. GREEN restored
18px actual height and native 0..QWIDGETSIZE_MAX bounds, and restored
two-line mode on the return switch. All 49 CTests, full module build,
and 21 native column checks passed. Evidence /tmp/am-orientation-red.log,
 /tmp/am-orientation-final-native.log and /tmp/am-orientation-suite.log.
No theme changes. Do not restart the running user OBS session.


## 2026-11-29 Material rotary scale contrast

Theme-derived gain, pan and encoder value arcs fit their real window
backing at a nominal 3.2:1; neutral tracks fit a quieter 1.65–1.8:1
range and pointers fit the material face at 3.2:1. Common polarity
prevents theme gradient stops from alternating across the backing.
Explicit custom gradient colors and outer integrated signal-meter
zones retain their authored behavior. Non-material rendering unchanged.
RED raster fixtures reproduced invisible colliding palette roles and
identical active/idle scales; GREEN checks painted pointer, active,
idle and active/idle contrast. 49/49 CTests and native module build
passed. Native OBS 32.2.0 Neumorphic Macchiato Rosewater and Latte Blue
probes passed 14 checks each, including new dB contrast against
sampled channel background (9.92 and 6.57 respectively). Captures
inspected: /tmp/am-mixer-rotary.iPpXYi and /tmp/am-mixer-rotary.DaLHJf.
No installation/push. Remaining: integrated meter zone separation,
arbitrary custom gradients, focus/glyph contrast, full paint profiling,
and selected source-row contrast. No exhaustive per-pixel guarantee
for gradient interpolation or antialiasing.


## 2026-11-29 Fork-informed native material relief

Adapted RikkaHub's bounded inset-edge technique and OpenCode's opposing
contact-shadow approach in the shared rotary-paint.h painter. Raised
faces use paired offset vector shoulders with a four-step falloff;
pressed faces have no exterior relief, and clipped inner edge bands
reverse the light direction while leaving the center palette color
unchanged. Short-side depth bounds apply to circular and wide controls.
Normalized gradient coordinates preserve the light direction on wide
buttons. No new widgets, blur buffers, timers, or graphics-thread work.
The renderer is an approximation of blurred shadows, not a convolution.

RED raster fixture reproduced center discoloration; GREEN checks exact
center, opposite edge lighting and outside transparency on light/dark
circular and wide shapes. Existing 1x/2x DPR and dock header state tests
pass. Full module build and 49/49 CTests passed. Isolated OBS 32.2.0
mixer-rotary probes with latest Neumorphic Macchiato Rosewater and Latte
Blue passed 13 checks each (material marker, palette-matched faces,
geometry, gain/encoder behavior). Captures inspected in
/tmp/am-mixer-rotary.L2zvUE and /tmp/am-mixer-rotary.EiJEu6.
No production installation or push. Remaining: glyph and arc contrast
on real custom surfaces, light-theme dB text readability, native
pressed/hover header raster checks, profile paint costs under load.
Colorway's selected light Sources row still needs a separate pass.


## 2026-11-29 AudioBus surface-aware color correction

The custom routing canvas now resolves actual button backing colors and
fits source/output text, node outlines and type pictograms against the
painted node fill, including selected and hovered tints. Canvas captions
are fitted against the window backing. Preserve palette hue where possible
and existing routing semantics/geometry. RED raster fixture reproduced
invisible labels with colliding Qt palette roles; GREEN focused test and
49/49 full local CTests, including module build. No production install or
push. Remaining: native OBS theme-switch acceptance, cable/port contrast,
rotary material pointer and arc contrast, other custom-painted widgets.
Pre-existing untracked Python cache left alone.


## Current handoff — 2026-11-25

Implementation checkpoint: `f111fbe` (native scene/source notes), installed
with rollback. Local 44/44 CTests; native notes 35/35, latest narrow
mixer 19/19 and property section 7/7. Current user-facing behavior is in
README.md and docs/user-guide.md. Current CI boundary is in docs/ci.md:
last completed hosted run 45740037866 at 58df432 failed command-center
and menu-augmentation; do not confuse local success with hosted qualification.
Workspace checkpoints exclude contextual notes and property preset files.
The entries below are chronological historical evidence, not a current
feature checklist.

Outcome: first real slice of Tampermonkey for OBS — independent artwork applied to real context-menu actions.
Verified: CMake module build against local libobs and Qt 6.4.2; Qt regression suite; OBS 32.2.0 isolated Xvfb profile with actual Colorway Rosé Pine — Pine theme and assets; 22 decorated actions, on/off/on rules hot reload, real pointer-click Rename opened native inline editor, isolated process graceful shutdown. Before/after and rename screenshots in docs/screenshots.
Locked: OBS receives only the transparent layout reservation; actual SVG rendered by our plugin; no OBS data/stream changes; no fork. Preserve original action state and existing icons unless rule opts in.
Remaining (exploratory, not accepted MVP scope): external SVG registry, rule inspector GUI, non-menu widgets, richer layout/painting hooks, portability and varied DPI/RTL/scrolling validation. OBS shutdown reported 3 unassigned memory leaks, not yet attributed.

## Slice 2 — native inspector (2026-11-18)

Outcome: capture native OBS widget identities and author contextual menu augmentation rules through a real GUI. Verified: built and both Qt CTests passed; real OBS 32.2.0 isolated profile captured OBSSourceLabel ancestry, captured live context menu, saved Scale Filtering scoped override, reopened popup (12 magenta pixels observed), removed exact override while preserving broader default. Screenshots in docs/screenshots. Current user's running OBS session and rules file remain untouched until they restart to load the new module.
Selector design: use QAction objectName when available, otherwise normalized text; scope by QMenu objectName or up to two neighboring action labels. Anonymous-menu scoping is heuristic and locale dependent. Rule updates are atomic and reject invalid JSON.
Remaining: widget decoration (read-only widget inspector currently), user SVG imports, richer property bindings, true unique scope for anonymous menus, accessibility/DPI/platform validation. Prior 3 unattributed OBS shutdown leaks remain open.

## Slice 3 — motion (2026-11-18)

Outcome: independent animation of injected menu artwork, keeping native OBS behavior and geometry. Implemented opt-in global motion, per-action soft/pop/spin/none presets, duration 60–600 ms, capped stagger, cached DPR-aware SVG rendering, continuous hover retargeting, dirty icon-region repaints, and a timer that stops at rest/on close. Inspector controls use existing atomic JSON writer. Verified 3/3 Qt CTests, including transition continuity, pixel changes, idle/cancel behavior, GUI serialization and invalid duration rejection. Real OBS 32.2.0 isolated profile: enabled motion using inspector, saved scoped spin/600 ms rule, captured four entrance frames and changing hover icon pixels. No change to user rules file. Scope deliberately remains menu artwork, not animations of whole windows, native row highlights, source widgets, or the entire theme. No wider platform/DPI validation or measured performance claim.

## Slice 4 — animated gradient tracks (2026-11-18)

Outcome: independent gradient decoration for native QSlider (including media elapsed and mixer faders) and QProgressBar. Opt-in global gradient settings, native palette or 2–6 colors, 400–12000 ms loop, existing global motion switch. Native style geometry including State_Horizontal for QSS, thumb keeps native hit target, supports inversion and RTL, progress text preserved via a narrow accent stripe. Shared 30 Hz clock driven only by visible nonempty tracks, no animation when motion off. QFileSystemWatcher reloads valid atomic/external edits. Verified: Qt CTests 4/4 (including regression for QSS horizontal groove), isolated OBS 32.2.0 Colorway Rosé Pine: paused media elapsed text unchanged, seek track 1246 changed pixels, mixer fader 1222 changed pixels, native seeking changed elapsed label, live motion disable stable, live gradient disable restored native appearance. Still open: real OBS determinate progress dialog, custom-drawn non-QSlider/QProgressBar controls, broader platforms/DPI/RTL real runtime, performance profiling and earlier unattributed shutdown leaks. No live user rules changes intended.

## Slice 5 — per-source audio reactivity (2026-11-19)

Outcome: opt-in audio-reactive mixer fader gradients and native meter nominal-color modulation. Verified native OBS 32.2.0 VolumeControl/VolumeName/VolumeMeter source and installed SDK; source binding uses the full current VolumeName text, weak-source identity checks and a public libobs volmeter callback that only publishes numeric envelopes. Same 30 Hz UI clock; 55 ms attack, 220 ms release; muted, stale, and absent sources decay to idle. Meter uses current native theme nominal color, restores it on disable, leaves warning/error and disabled color properties untouched. No native volume/seek or video output edits. Verified Qt CTests 5/5 and real isolated OBS 32.2.0 Rosé Pine with tone/silence sources: independent fader pixels (1218 vs 0), meter nominal tint changed (325 pixels), sampled warning/clip and silent meter regions unchanged, native mute stops flow. GUI persists both flags; user settings preserved. Scope remains magnitude envelope, not FFT/beat sync, full gradient meter paint, or support for other OBS UI layouts/versions. Named OBS/Colorway var(--token) resolution discussed in preceding slice remains unimplemented; palette-derived gradients and native meter theme color remain supported. Performance profiling, rename/rebuild runtime stress and prior shutdown leak attribution remain open.

## Slice 6 — rotary mixer controls (2026-11-19)

Outcome: reversible rotary presentation for selected or all mixer faders. Original slider stays in native layout and handles values, focus, wheel/key behavior and slider signals; relative drag and independent rotary paint; minimum size restored if not externally modified. Knob source scope uses exact full VolumeName labels; empty list means all mixer sources. Independent enable flag, theme palette default and existing gradient/audio modulation available. Verified 6/6 Qt CTests and isolated OBS 32.2.0 Colorway Rosé Pine: selected Tone test knob only, silent fader unchanged, 242 animated ring pixels, native dB label -12.0 to -3.5 after drag, live disable restored slider at -3.5. Remaining: generic widget-targeted knob rules, actual horizontal mixer testing, rename/rebuild/theme geometry stress, compact custom layout, named theme tokens, full meter gradients, performance profiling and previous leak attribution. No live user rules changed.

## Slice 7 — collapsible dock panels (2026-11-19)

Outcome: session-only dock roll-up controlled by middle-click on the native
title bar and Tools → UI Augment Panels. Original contents retain identity,
temporary height constraint rolls dock up; width minimum avoids Qt shrinking
the whole column when contents are hidden. Expand restores original constraints
and requests original dimensions; exact sibling geometry is not guaranteed.
Guard floating/tabified/vertical-title docks; restore on close, relocation,
main close or plugin unload. Verified real isolated OBS 32.2.0 Colorway:
Sources header collapse/expand and same column width, Scenes manager collapse
and Expand all. Qt panel regression covers width, height, original content,
gesture, tab guard and close restore. No rule config changes. Remaining:
animated height transitions, header affordance, collapse persistence if desired,
more complicated layouts, horizontal sibling behavior and broader platform tests.

## Slice 8 — integrated rotary peak meter (2026-11-19)

Outcome: eliminate the separate tall native meter for knob-enabled sources by
drawing a separate outer peak ring around the existing rotary gain control.
Reads max channel peak (dB) and sample/true peak mode via public libobs API,
uses native nominal/warning/error color properties, -60..0 dB scale,
-20/-9 thresholds, 1s peak/clip hold and 30 dB/s fall. Independent of decorative
motion. Default on for knob-enabled channels, opt out via gradient.knobMeters.
Only paired VolumeMeter in volMeterFrame is hidden and restored; if binding
fails use native meter. Tests verify fallback, real paint differences, warning
color, slider value/size preservation and motion independence. Real isolated
OBS 32.2.0 Colorway verified selected knob + original adjacent channel,
mute changed 567 pixels in knob region with unchanged -1.9 dB gain, native
meter restored live, both integrated knobs, drag changed native gain to 0 dB.
Combined peak is not full independent stereo/magnitude/input peak, fixed
thresholds; horizontal/rebuild/rename/other versions and performance unverified.
Earlier named tokens and leak attribution still open.

## Slice 9 — Inspector workspace (2026-11-19)

Outcome: consolidated existing functionality into four native tabs: Menus &
widgets, Mixer, Gradients, Panels. Adjustable capture delay, action search,
existing rule icon previews, optional technical details, source checklist
discovered from actual mixer widgets, exact offline names, capture routes to
the selected source, palette preview and native color picker, explicit
shared Apply/Reload with unsaved indicator and conflict rejection. Panels
entry routes into the same inspector. Existing rendering engines and rule
formats retained; unknown gradient fields preserved. Real isolated OBS
32.2.0 Colorway: source selection changed both channels to integrated knobs,
custom palette persisted and recolored the controls, panel collapse/restore,
source and menu captures. All 8 CTests pass including stale write and
empty selection regressions. No named-token resolver or arbitrary widget
editor added; earlier renderer limitations remain. Source list discovery
only covers current mixer widgets, with manual offline-name fallback.

## Slice 10 — rotary meter visibility repair (2026-11-19)

User reported missing meter rings. Inspected current running OBS 32.2.0,
Solarized Dark+, with knobs, knobMeters, audioReactive and Motion enabled.
Correct plugin installed; probes attached to Media Source and Live Latent:
TTS. Actual mixer screenshot showed extremely dark idle outer tracks;
Media Source muted, TTS signal not established at capture. Root visual
defect reproduced with dark palette: idle scale lacked recognizable
warning-zone pixels. Fixed by drawing distinct dimmed nominal/warning/error
segments and thicker outer ring; active fill retains native colors.
Hidden native meters no longer re-register as decorative pulse targets.
Additionally found horizontal mixer repolish could shrink knob; regression
reproduced native minimum reset, repair reasserts integrated size while
preserving newer native constraints for restoration.
Real isolated OBS tone/silence channels verified visible idle zones, active
peak and muted idle, full-size horizontal knobs and live switch to vertical.
Isolated theme remained Rosé Pine despite setting Solarized Dark ID; exact
dark palette covered by Qt regression, not verified on live user session
with audio. Do not claim user TTS signal path repaired until exercised.
Current user config untouched. Open: full stereo meter, named OBS theme
tokens, rename/rebuild stress, generic widget targeting and profiling.

## Slice 11 — slider thumb/gradient seam (2026-11-19)

User screenshot of Synthwave84 filter property sliders showed cyan native
sub-page wedges between the animated rounded cap and white thumb. Reproduced
24 native cyan seam pixels with Colorway-like Qt stylesheet. The old renderer
ended before the thumb bounding box, then rounded both ends; Qt stylesheet
SC_SliderHandle alone also redraws the native page (confirmed Qt source).
Fixed by clipping a full-groove gradient at the thumb center, comparing
native style paint with the handle moved away in a small cached patch,
preserving the genuine handle silhouette and recompositing identifiable
solid-color antialias edge pixels. Complex ambiguous pixels remain native.
Regression: zero cyan seams at values 5, 50, 95, 100, inverted/RTL and
vertical, white thumb center retained. Full 8 CTests passed. Actual isolated
OBS 32.2.0 color correction filter property sliders with contrasting orange
gradient showed clean joins, native saturation drag 0.25 to 3.40; vertical
mixer faders also visible. The isolated instance still used its existing
Colorway palette despite requested Synthwave84 ID, so exact user variant
and plugin filter dialog not directly exercised. No changes to live settings,
theme or user OBS session. Higher-DPI and complex image/shaded thumb styles
need broader verification. Earlier gaps remain tracked above.

## Project identity — Aftermarket (2026-11-19)

User selected Aftermarket, inspired by automotive customization culture, and
requested a new GitHub repository with existing work and history. Project-facing
name updated; retain existing module/config identity and local checkout to avoid
breaking installations. Remote target: myrqyry/aftermarket. Private initially
pending public visibility/licensing decisions. No release or binary packaging
implied by source publication.

## Slice 12 — compact native menus (2026-11-19)

User disliked context menus spanning the screen. Qt 6.4.2 source confirms
clamping QWidget height alone does not establish native scroll flags. Added
reversible compact stylesheet and native overflow pages with original
QActions; logical rule labels/IDs preserved across pages. Keep the last four
commands on the top-level menu when feasible; no arbitrary semantic reordering.
Default enabled, inspector toolbar checkbox and compactMenus JSON opt-out.
Skip menus with embedded QWidgetActions or tear-off behavior.
RED regression: long menu exceeded the budget. GREEN: original actions
reachable, keyboard native exec return and root triggered signal exactly
once, scoped icon resolution, restoration, final commands kept, embedded
widget exclusion, toggle and inspector persistence.
Isolated OBS 32.2.0/Colorway: source context popup 277x720 before, 254x436
final, overflow 240x203. Earlier intermediate overflow Rename clicked and
native inline editor opened; final screenshot shows direct Rename, Remove,
Filters, Properties and middle overflow with existing native submenu arrows.
Multi-monitor, other DPI/platforms, very large fonts and third-party
dynamic menus require wider runtime validation. No theme or live config
changes. Remaining unrelated gaps stay open.

## Slice 13 — browse-first menus and explicit overflow (2026-11-19)

User corrected the earlier automatic overflow behavior: they want to view
all choices without an extra click, especially filter and theme lists.
Replaced automatic overflow with native columns on the local Qt 6.4.2 ABI,
retaining compact row spacing and original QAction objects. Explicit scoped
menuOverflow rules alone can move an action; inspector checkbox independent
of icon edits. Native source menu measured 554x312, effect filter picker
500x204 with all 18 choices visible; selecting an item in the second column
opened OBS's original Filter name dialog. Native context placement corrected
near the pointer. The Appearance theme/themeVariant QComboBoxes use a
separate searchable grid for long lists. Qt test with 120 entries verifies
wrapping, search reset, actual mouse selection and native activation.
Isolated OBS exposed just one Colorway style despite copied variant files,
so real populated theme selection remains unverified. Qt private columns
are version-gated; other versions use compact native rows. Large lists
may need scrolling, never automatic hiding. All 8 regression tests passed
on the local Qt version. User rules and themes unchanged; no automatic
overflow migration needed because old overflow was generated, not saved.

## Slice 14 — preserve Source context menu's single column (2026-11-20)

User disliked two columns on the ordinary Source context menu, specifically
not the multi-column choice pickers. Added source-command-group recognition
(Order, Transform, Filters, Properties) to exempt that task-oriented menu
from the native column reflow while retaining its compact styling and
explicit placement rules. RED regression: source menu reflowed into multiple
columns. GREEN: all original action rectangles share a single x position;
existing long choice-list test still verifies multiple columns.
Actual isolated OBS 32.2.0/Colorway: Source context 275x611 in one column;
original Filters action opened actual filter dialog, whose Add Filter list
remained 500x204 with two columns. Theme-picker adapter unchanged.
No change to user rules, theme files or the live OBS process. The signature
uses OBS's English Source action labels; localized or unconventional third-
party Source menus may require an improved contextual locator.

## Slice 15 — native menu content editing (2026-11-20)

User requested Linux Mint Nemo Actions-style customization: remove selected
defaults and add user-defined entries. Inspected installed actual Nemo
.nemo_action format for Name, Exec, icon and conditional selection inspiration.
Added menuHidden (independent scoped, reversible removal of QAction from
QMenu, without mutating or deleting the action) and menuCustom (stable ID,
label, executable, argv array, optional known icon, explicit menu scope).
Actual execution uses QProcess::startDetached, never an implicit shell.
Icon and motion rules remain independent. Native action ordering and state
restore when menu closes. Hidden beats conflicting overflow placement.
MenuLayout preserves Source context's single-column identity before hiding
sentinel actions. Custom entries are popup-lifetime objects, deleted on close.
A new Inspector checkbox hides the selected default; Add custom... opens a
label/program/arguments/icon editor; Manage entries... restores hidden
defaults, edits/deletes custom entries, and has a Show all view reachable
without menu capture. Atomic file editing, schema validation and unknown
settings preservation retained. Only append custom actions; no reordering,
grouping, native binding, selection placeholders or Nemo file import yet.

TDD: RED missing APIs; GREEN QAction restoration, untouched signal
connection and checkable state, exact program argv to temp test file,
menu scoping, conflicting hidden/overflow, user config validation, model
and Inspector UI actions, global recovery without capture. Actual isolated
OBS 32.2.0/Colorway Sources menu with Remove hidden, Test custom entry
at bottom, physically clicked entry and verified generated test file.
Native menu and global management dialog captured from isolated OBS.
Do not assert the user's live source-specific command behavior was tested
or that arbitrary external programs succeed in all environments.
Existing live OBS and user's rules unchanged; local commit/install only,
no automatic GitHub push. Further hardening: dynamic menu rebuild/reuse,
internationalized anonymous selectors, program launch failure feedback,
custom sorting/submenus, and selection-aware arguments.

## Slice 16 — full native menu inspection and selected submenu choices (2026-11-20)

User requested an optional complete listing of available actions from a
captured context menu, including nested submenu choices, and opt-in selected
choice summaries on parent menu entries (such as Lanczos and selected source
colors). No external file-manager naming used for the feature.

Implemented Inspector's List submenu items local toggle. Recursive native
QMenu snapshot preserves original action text, each submenu's object name,
sibling labels, checked state, disabled state and separators. It bounds
traversal to eight levels and 500 entries and guards cycles. The OBS
ColorSelect QWidgetAction's eight preset buttons are individually listed
read-only, including checked preset from its native 2px selection border.
Nested checkable choices can be scoped for hide/overflow edits, but the icon
painter still correctly excludes them. Default compact inspector view stays
unchanged unless the checkbox is selected.

Root-level showSubmenuSelections boolean persists opt-in (default false).
For menus that expose a single checked QAction, parent text temporarily
includes that choice. For OBS ColorSelect's custom widget, the selected
preset appears as Red/Yellow/Green/Cyan/Blue/Magenta/Dark gray/White.
Other color selections use the actual native label if available; no guessed
custom color hex. Qt QAction text is restored after menu dismissal, and
matching uses original text while menus are open. Submenu aboutToShow
refreshes parent status on the next event-loop turn for lazily updated checks.
Ambiguous multi-check groups do not claim a single selection.

RED/GREEN Qt tests: nested tree and child scope, UI toggle and persistence,
native checked/unchecked states, label restoration, ambiguous multi-check,
custom QColor fallback, OBS ColorSelect preset selection, and submenu
aboutToShow refresh. 8/8 full Qt CTests pass. Real isolated OBS Studio
32.2.0 Colorway test: clicked Lanczos, selected source color Red, reopened
native popup and observed Scale Filtering · Lanczos and Set Color · Red.
Real inspector lists child projector items, separators, filter choices,
the source color presets and selected Red, with a verified screenshot.
Saved readable screenshots in docs/screenshots/readme. Live user rules,
source state, themes and running OBS left untouched. Installed v0.13.0
locally, verified identical module and live rules SHA. No push performed.

Remaining: dynamically generated child actions unavailable until their
submenus populate, arbitrary non-OBS QWidgetAction introspection, custom
color hex resolution, broader DPI/platform/RTL and localization testing,
and the unrelated previously tracked work.

## Slice 17 — dockable native Preview workspace (2026-11-20)

User asked whether OBS's video preview could operate as a dock. Inspected
OBS 32.2.0's actual OBSBasic.ui, OBSBasicPreview lifecycle and Studio Mode
handlers. The preview belongs to canvasEditor inside centralwidget, with
the separate contextContainer source toolbar also in centralwidget; Studio
Mode adds programOptions/programWidget into the previewLayout. An early
canvasEditor-only dock worked but left a huge empty center and opened a
tiny video tile, so it was rejected.

Implemented an opt-in native QDockWidget in Panels, moving the ORIGINAL
QMainWindow::takeCentralWidget() (preview, preview-disabled display, scene
source controls and Studio program) into Preview dock, not duplicating a
renderer. No original widgets or QActions deleted. Supports native dock
rearrangement, floating, closing/reopening through Panels, and reversible
setCentralWidget restore. Native QWidget tree identity survives transitions.
The feature is session-only; default is the original fixed preview.
Qt tests cover identity, source context contents, dock close/show, floating,
exact reparent/recover, invalid host, restored on main Close, and deleting the
temporary QDockWidget rather than leaving a serialized reference.

In narrow docks (<760 logical pixels), the native previewLayout is switched
to BottomToTop in Studio Mode, otherwise retains the original Qt direction.
Handles program widgets added/removed after docking, and Studio Mode already
on at the time of conversion. Restores the exact pre-conversion direction
on undock. Floating opens at the last dock size and origin, clamped to the
screen so a native minimum/preferred display size cannot swallow the entire
desktop. The user can resize the floating window afterward. Reflow does not
change user OBS profile settings.

Actual isolated OBS Studio 32.2.0 / Colorway X11 test: native video continued
to render; studio preview/program stacked within the right-side dock; native
Studio Mode disabled and enabled while docked correctly switched between
one preview and Preview/Program; native double-click floated the Preview,
final 727x424 at +705,+522 fully on 1440x1080 display, and Panels restored
the existing Studio central view. Actual File → Exit closed gracefully after
docking. Saved user.ini DockState (isolated profile) did not contain the
Aftermarket preview dock identifier. No user's live OBS process, real rules,
theme or scene collection modified. README native captures recorded.
Any current dock redistribution is not guaranteed to restore pixel-exact.
Not verified: live stream/record output, Wayland, non-Linux, long-term native
rendering behavior or exotic dock/tab changes.

## Slice 18 — responsive Studio Mode shell (2026-11-20)

User showed how OBS's original Studio Mode looked cramped and disorganized
inside the new dock and asked for genuinely dynamic responsive behavior.
Revisited actual OBS 32.2.0 source: canvasEditor contains the native Preview
and Studio Mode adds programOptions and programWidget. OBS QuickTransition
code explicitly reinterpret_casts programOptions->layout() to QVBoxLayout,
inserts buttons at index 3, and reuses QPushButton signals. Therefore no
replacement layout class, clone renderer, duplicate transition buttons or
rewiring was acceptable.

Implemented a small dock-only Studio toolbar with Auto/Both/Program/Preview
buttons, retaining native OBS output/preview surfaces. Auto chooses native
side-by-side at >=900px, stacked below, and Program focus below 430px width
or 380px height. Both keeps both videos, with a 3:2 Program preference in
stacked mode; Program/Preview focus selectively hides only the other video,
and restores it on mode change or undocking. The compact labels use 12px
type and restore their original Qt fonts. Original layout direction,
alignment, stretch factors and native central widget identity are restored
on undock/OBS close. Modes are session-only, not new persistent settings.

In compact mode, preserve OBS's original QVBoxLayout object and every
quick-transition QPushButton, slider, menu and signal. Reorient it horizontally
inside a bounded, native QScrollArea in place of the original layout item.
Chevron buttons browse its horizontal scroll range, including the native
T-bar. This prevents the original quick-transition buttons from forcing
the dock/window beyond available screen width. The scroll area uses QWidget
ownership transfer with takeWidget() on wide reflow, Studio Mode teardown
and undocking; native programOptions is never deleted by Aftermarket. A
QPointer-based deferred cleanup handles OBS deleting its controls during
Studio Mode exit, and listens for options layout changes to update widths
after dynamically adding/removing native quick transitions. Qt scrollbar
signals update arrow states without reentering Qt layout geometry.

TDD: RED failures for missing responsive modes/toolbar, focus distribution,
bounded scrolling, and dynamic quick transitions. GREEN: mock OBS canvas
with 12 native quick transitions, arrow scrolling, button signal identity,
dynamic button insertion/removal, automatic focus, wide-to-narrow resizing,
preexisting Studio Mode and Studio Mode teardown/recreation, exact fixed
preview restoration, previous panels behavior. All eight CTests passed.
Real isolated OBS 32.2.0/Colorway X11: narrow 580px floating dock stacked
Program and Preview with native quick controls in bounded scroll bar; right
arrow physically clicked and verified translated the button strip so Fade to
Black and the T-bar were accessible. Actual Program/Preview/Both/Auto
buttons tested; native Studio Mode switched off and back on without a crash.
Floating resized to 1080px side-by-side with original native vertical
transition controls; resized back narrow; restored fixed central preview
using Panels UI with original video and transitions visible. Native screenshots
saved for README. Isolated scenes contained no live user media and did not
start streaming/recording. Existing live OBS, user rules and Colorway untouched.

Remaining ideas, not implemented: animated transitions, PiP/focus inset,
persistent named studio presets, arbitrary drag arrangement of the two
native video panels, verification of actual broadcast/record output, Wayland,
Windows/macOS, RTL/multimonitor stress, and support beyond verified OBS 32.2.0
Qt 6.4.2.

## Slice 19 — trailing selected submenu values (2026-11-20)

User wanted Show selected submenu choices to stop appending plain text:
right-align the active value, use a distinct secondary/accent color, and
enclose it in parentheses instead of separating it with a dot/dash.
Preserved the existing setting (opt-in). Replaced temporary QAction text
rewriting with a painter-owned, mouse-transparent overlay row for choices.
Original QAction text remains unmodified for native shortcuts, menus,
inspector matching, and accessibility label continuity. Values are right-
aligned before the native submenu arrow (mirrored in RTL), colored from
the active Qt theme's QPalette::Link, and elided inside parentheses when
space is constrained. The menu's minimum width is increased only as
needed for non-overlapping labels and trailing values and restored on hide
unless an external actor modified it. The transient choice property is
also cleared on hide, and asynchronous submenu updates repaint without
changing native text. UI tooltip/status and README wording now match.

TDD RED on the old QAction title mutation, then GREEN. Tests assert
unchanged native labels, trailing theme-aware nontext pixels, native hit
targets, animated/recomputed choices (first/Lanczos/Bilinear), color preset,
state/property cleanup, minimum width restoration, RTL and setting off.
Actual isolated OBS 32.2.0 / Colorway screenshot verified source menu's
parent labels at left; colored, parenthesized choices aligned at right;
original arrow remains at far edge. Clicked the real Scale Filtering submenu
and selected Lanczos; reopened menu showed (Lanczos) aligned with other
value labels. Replaced README's prior captured screenshot with verified
native menu pixels. No modification to user's real OBS state or rules,
no GitHub push. Further validation: other platforms/themes, very narrow
screens and custom QStyle arrangements.

## Slice 20 — theme-aware native transform frame and rounded visual handles (2026-11-20)

User supplied actual OBS preview screenshot of red square transformation
handles and asked for more modern, Colorway/theme-aware frame and points.
Inspected OBS 32.2.0 upstream OBSBasicPreview.cpp and OBSBasic_Preview.cpp.
OBS draws selected/crop/hover transforms with libobs graphics in RenderMain,
not Qt widgets. Native GetSelectionColor/GetCropColor/GetHoverColor read
Accessibility OverrideColors and SelectRed/SelectGreen/SelectBlue from OBS
user config; native grip picking uses HANDLE_RADIUS 4 and selection radius 6.
Do not falsely claim that styling enlarged native hit regions.

Added opt-in root modernTransformFrame false default, atomic Controller
getter/setter and immediate Inspector Gradients tab toggle. Runtime
NativeTransformColors uses OBS frontend's user config; saves prior presence
and values of the four affected keys, sets theme palette Link/Highlight/
bright Link (packed 0xAABBGGRR, alpha=255), and restores on disable or
frontend exit/unload. If an external settings editor modifies any applied
value, it relinquishes the changed key, restores unaffected values and
does not immediately overwrite the external edit. No user ini saves from
the plugin. A theme-dependent state change updates the in-memory colors.

A Qt child drawing overlay was tested and observed BEHIND OBS's native
graphics. A native X11 child did not fix z-order. Using a transparent
mouse-through Qt Tool transient window with a compositor did: actual
Colorway/OBS 32.2.0 preview showed a contrast halo, thin accent border,
round dark-filled 6.4px corner and 5.1px edge handles, with accented hover
states. Original OBS GPU display remains untouched. XTest physically dragged
a real native source corner (selected scene quad moved from 269.6,10.0 to
245.6,-3.5); overlay followed and input still passed to OBS. An explicit
disable/re-enable in a large fitted preview showed square native handles
and rounded styled handles respectively with measured changed pixels.
Documentation uses the actual larger preview capture.

Quad coordinates derived from selected unlocked visible video scene items'
libobs box transform, mapped to current fitted preview with OBS's 10px
preview edge inset. The percentage label is truncated from actual scaling;
decorations only show when its current value matches the fitted transform.
Custom fixed zoom (including tested 12%) hides the floating art rather than
risk incorrect positions, while native transform handles still work. Groups
are skipped as their child-space transforms need separate handling.
Tool window hides when OBS is minimized/inactive or a popup takes focus;
no extra input capture or render output modification.

TDD tests: transform-visual pixel shape, empty state, transparent mouse
input, tool-window flags, fitted-zoom guard; transform-color preserves
existing and missing config keys, follows theme updates, avoids clobbering
external edits; Inspector controller toggle/default. Real isolated OBS
Colorway X11, compositor and Xvfb GUI checked selection, hover/resize,
custom zoom hide, live opt-out, restored native visuals. Full suite includes
these two new tests. Real user profile, scenes and live OBS process not
changed. No push unless explicitly requested. Current limits: native hit
radius unchanged, groups skipped, graphics-layer compositor required for
round art, no Wayland/Windows/macOS validation, custom zoom not covered.

## Slice 21 — optional native property group folding (2026-11-21)

Scope: safe first part of the dock/settings/property brainstorming. Built an
opt-in `PropertySections` observer that finds *ordinary* `QGroupBox` sections
inside genuine `OBSPropertiesView → PropertiesContainer` widgets. Adds a small
arrow at each section header and uses Qt 6.4 `QFormLayout::setRowVisible`
on existing rows. No native widget is reparented, cloned, or disconnected;
filter values, original row visibility, and native enable/check state are
preserved. Disabling the feature restores original row visibility and removes
arrows; destroying a dialog tears down the observer's entries.

Inspector → Panels has an immediate checkbox. Its `collapsiblePropertyGroups`
bool persists atomically in the existing rules JSON; default false. Native
checkable groups (whose checkbox controls property enablement), unrelated
QGroupBox widgets, and ungrouped property rows are deliberately not modified.
Group fold positions are not persisted across OBS rebuilds.

TDD: `property-sections-test` covers source ownership matching, fold/restore,
preserving native values, initially hidden rows, dynamic new group attachment,
non-OBS exclusion, checkable group exclusion, and teardown. Inspector test covers
rules persistence and immediate toggle behavior. Full CTest: 11/11 green.
Isolated OBS 32.2.0 Xvfb with a copied scene/profile and freshly built module
loaded successfully and opened an existing color-correction filter without a
crash; that filter has no native group, so the *real OBS group-arrow interaction*
is not yet verified. No live user OBS process or profile modified. Native
property-group testing across plugins and themes remains needed.

## Slice 22 — reversible Audio Mixer backside + native routing (2026-11-21)

Outcome: the first dock-backside implementation is usable without replacing
OBS's native Audio Mixer. `DockFaces` temporarily hosts the **same native
QDockWidget content** on its front and a plugin-owned `AudioPatchbay` on the
back; a compact in-content flip button remains present in tabbed docks.
Optional native-tab prev/next buttons raise OBS-owned sibling docks.
Enabling/disabling is immediate via Inspector → Panels and persists as root
`mixerBackside` (default false). No arbitrary user-defined editor, dock
size presets, extra DSP, virtual audio routing, or OBS Settings-page injection.

The patchbay draws source-to-track cables, and has both clickable endpoints
and accessible track buttons. It also provides the native three-state
monitoring selector. The bridge enumerates live libobs audio sources with
stable UUIDs; edits reacquire an owned source reference by UUID and release it
after reading/updating the existing mix mask or monitor mode. Source rename or
deletion cannot retarget an edit by display label. It refreshes from OBS while
visible; reads/flip actions alone don't modify scene audio.

TDD: new `dock-faces-test` covers original widget identity/faders, flip,
tab sibling selection, detach, repeated attach, close and destruction. New
`audio-patchbay-test` verifies backend-authoritative updates, unaffected
tracks, source rename and removal, monitoring and empty state. A queued dock
location event originally segfaulted after detachment; regression reproduced
it, and guarded QPointers plus a receiver-owned timer fixed it. Inspector
tests verify opt-in persistence and toggle. Full CTest 13/13 passed.

Real OBS 32.2.0 in isolated Xvfb + copied scene/config with Colorway loaded
the plugin, displayed the normal mixer with added header, flipped to the
patchbay, and showed two actual audio sources. A click to enable Silent test
track 4 reflected in the **original Advanced Audio Properties** window,
and enabling track 6 in that native window reflected in the patchbay.
Changing monitoring to Monitor Only on the patchbay succeeded.
On normal File → Exit, copied scene collection persisted Silent test mixers
mask 41 (tracks 1+4+6) and monitoring_type 1, while Tone test stayed mask 1,
monitoring_type 0. Original faders rendered and remained interactive after
flipping back. Restarting isolated OBS reloaded mask 41 / monitoring 1 and
showed the updated face header; normal exit succeeded again. All changes
to copied disposable OBS state; the user's running instance and actual
profile were untouched. Image:
`docs/screenshots/readme/mixer-patchbay.webp`.

Remaining: varied OBS versions/platforms, live runtime source churn,
more complex tab groups, native UI update during dock relayout, monitoring
on multiple audio devices, user-defined back providers, size presets, and
long-running performance/teardown stress. No remote push.

## Slice 23 — Theme/Style picker text clipping regression (2026-11-21)

User supplied a photo of OBS Settings → Appearance → Style, with 166 Colorway
variants spread across four spaced columns. Labels were rendered as repeated
`Catpp...`/`EarthB...` fragments despite abundant blank width per column.
Inspected current Qt picker and actual Colorway metadata: the source strings
are intact; `QListWidget::setGridSize` spaces items but does not size their
delegate paint rectangles. A Qt offscreen probe showed 180px grid step with
only 83px visual item width. This was presentation clipping, not bad data.

TDD: extended the actual popup test to 166 items with 52 long, similarly
prefixed Catppuccin names. Required `visualItemRect.width` to match each
allocated grid cell; observed a failing assertion on the old implementation.
Fixed with explicit `QListWidgetItem::setSizeHint(gridSize)` for all items
after determining grid width. Focused menu test then passed, including text
filtering, scroll/selection of item 83, original combo activation, and native
model preservation. The guard preserves screen-based column bounds and
tooltips for genuinely overlong labels.

Isolated OBS 32.2.0/Colorway with copied user theme files launched and showed
native Appearance controls without a crash; however the isolated OBS profile
exposes only one selectable Style despite 332 copied .ovt files (pre-existing
test-profile limitation). Thus the full 166-entry *real OBS* popup was not
visually validated in that instance. The changed code is also subject to the
existing theme-picker opt-in gating via Compact menus. User's OBS instance and
settings were not changed. No push.

## Slice 24 — opt-in alternating backgrounds for native Scenes and Sources (2026-11-21)

Added independently toggleable native SceneTree and SourceTree row striping.
Inspector → Panels → Alternating list backgrounds offers Scenes/Sources switches
and two separately configurable opaque colors, Normal and Alternating; both
color slots may instead inherit the OBS theme (the default). Settings persist
atomically as a validated optional `listRows` root object in rules.json,
with controls updating live and failures rolled back.

The presentation adapter attaches only to the actual OBS widgets by Qt
class identity + objectName. It preserves native models, index widgets,
source-specific color presets, selection, hover and drag/drop. Sources use
`QListView::setAlternatingRowColors` with the two native palette roles.
Colorway's Scenes list has a global QSS `QListWidget::item:alternate` rule
that overrides Qt palette colors; for custom colors the adapter adds an
in-view `SceneTree::item` color rule ONLY for unselected, non-hovered list
rows, preserving the original native stylesheet. Scene tile/grid mode
temporarily suspends row striping and then restores it on return to ListMode.
On toggle-off, teardown or plugin unload, original flags, palette and
stylesheets are restored; Qt theme/style changes are reconciled rather than
retaining our colors as the next "native" palette.

TDD: 14/14 full CTests passed. New `row-stripes-test` exercises both target widgets, excludes
generic/third-party lists, preserves original source index widgets,
selection highlights and source styles, applies custom normal/alternate
colors, restores edited themes, and guards a reproduced grid-mode QSS
restoration failure. A second red test reproduces Colorway-like
QListWidget::item:alternate stylesheet precedence with rendered-pixel
comparison; a scoped SceneTree override makes it pass. Inspector tests
cover atomic storage, invalid settings, two immediate toggles and
theme-reset. Screenshot: docs/screenshots/readme/alternating-scenes-sources.webp.

Real isolated OBS 32.2.0 with the actual Colorway theme, copied profile and
three scenes: Sources row 2 changed from configured #606088 to native
#191724 when disabled (pixel at x199,y556), while Scenes remained enabled;
Scene row 2 rendered #606088 after the theme-specific scoped override,
and selected Scene row 3 remained OBS's native #31748f. Disabling Scenes
returned row 2 to native #191724 while Sources remained #606088; re-enabling
returned it to #606088. Scoped UI toggles persisted only to the disposable
OBS profile. User's live OBS, themes and source settings untouched.

Limits: other widgets and third-party list implementations are excluded,
and no claim is made about all Qt/OBS platforms or custom themes. No push.

## Slice 25 — native OBS menu bar as one hamburger (2026-11-21)

Accepted direction: replace OBS's top-level File, Edit, View, Docks, Profile,
Scene Collection, Tools and Help labels with one `☰` control, not a second
toolbar squeezed alongside them. The freed area may later host shared action
strips/status icons, but none are invented in this slice.

Implemented `MenuBarCompact`, a small, opt-in runtime Qt adapter for
non-native `QMenuBar`. It moves **existing QAction identities** from the
bar to a submenu of a new hamburger `QMenu`; original QMenu objects,
action callbacks, shortcuts, disabled/checkable states and plugin-owned
Tools entries stay intact. An action-event observer captures top-level menus
added later by other plugins. The class restores the original action order
on disable/unload and destroys its plugin-owned popup and shortcut on
teardown. Width reserves room for long names and submenu arrows.
The native corner widget (if any) remains untouched. MacOS-native menu bars
are excluded rather than hacked.

Inspector → Menus & widgets adds a separate `☰ Menu bar` toggle. It writes
`hamburgerMenuBar` (default false) atomically to rules.json. Startup
reapplies the setting after native Tools actions exist; disabling restores
the classic bar immediately. Alt+M is registered as a Qt window shortcut.
`Compact menus` remains a distinct preference for popup density.

TDD: full CTest suite 15/15 passed. New `menu-bar-compact-test` first failed without its adapter; now
checks exact pointer identity of original menus/commands, top-level
consolidation, preservation of existing menu-bar corner widget, dynamic
plugin menu additions, native action callbacks and accelerators, repeated
toggles, native restore order, deleted plugin menus, synthetic Qt Alt+M
press/release opening the menu, shortcut removal on disable, full
plugin-owned popup removal on teardown, and empty/unrelated menus.
Inspector test covers immediate toggle, original menu restoration and
persistent config bool.

Isolated real OBS 32.2.0/Colorway under Xvfb with copied disposable profile
and rebuilt module loaded with opt-in persisted: menu bar showed a single
hamburger. Clicking displayed all eight original OBS submenus. Hovering
Tools opened the original menu with OBS and third-party plugin actions,
including UI Augment Inspector and Panels. Selecting Inspector from that
submenu launched the original settings window. Toggling `☰ Menu bar` off
restored the original File/Edit/View/... labels immediately; the copied
rules.json persisted false. Restart after rebuild with true showed the
hamburger again, and the updated menu width kept Scene Collection clear
of its submenu arrow. Screenshot:
`docs/screenshots/readme/hamburger-menu-bar.webp`.

Limitations: synthetic Xvfb Alt+M key injection did not visibly open the
popup even though Qt key-event regression passed; actual keyboard shortcut
needs validation with a window manager. When new top-level plugin menu
entries are created while compact mode is active, they are appended in
observed order; incompatible plugin code that requires inserting before
an action removed from the menubar may need an adapter extension.
No additional user-customizable status controls or menu-bar styling
framework added. User's running OBS process, configuration and installed
plugin remain unchanged. No push.

## Slice 26 — persistent emergency UI recovery hotkey (2026-11-21)

User request: an emergency-mode hotkey to recover the UI when an Aftermarket
customization traps native OBS controls. Implemented Ctrl+Alt+Shift+F12
(in-app/Qt application shortcut, with application-wide KeyPress filter that
can intercept even an open QMenu). Also added a native Tools menu action
for emergency restore and, when safe, a separate *Resume UI customizations*
action. The emergency keystroke only engages safe mode; it cannot toggle
customizations back on.

Safe mode persists via an independent `safe-mode.flag` marker adjacent to
`rules.json`, committed via QSaveFile *before* live restoration. It never
changes the user's rules, scene collection, audio routing, theme or recordings.
Marker presence makes the plugin fail closed during startup even if the
rules file is broken or unreadable. Resume is explicit through the native
Tools menu and clears the marker only after the normal UI adapters are
successfully reinstated.

Controller gained `setRuntimeSafeMode` and an optional initially
suspended constructor path: menu overlays/theme picker and gradient/audio/
rotary effects stop and restore original Qt controls, and the file watcher
cannot re-enable them. Initial safe startup does not attach menu overlays.
Plugin UI teardown restores collapsed panels and native preview, unwraps
Audio Mixer dock backsides, returns original top-level OBS QActions,
restores Scene/Source palettes/stylesheets, removes property collapse
controls and transform overlay; it keeps OBS itself running.
The runtime activation callback is queued so that removing an active
hamburger QMenu or Inspector cannot destroy a widget mid-signal. Restoring
the UI recreates the adapters with saved preferences. The emergency
key and tool actions remain available independently of the main inspector.
Backend availability is unchanged: no service/recording actions are invoked.

TDD: full CTest 16/16 passed. New `emergency-recovery-test` verifies the full chord (including
keystroke while a popup is active), partial chord/repeat suppression,
independent marker persistence, repeat safety, failed resume preserving the
marker, successful explicit resume and unchanged rules file. `menu-test`
includes a regression for live suspend/resume of original native QAction
artwork/layout and a RED→GREEN startup test showing that an initially
suspended Controller attaches no menu decoration until resumed.

Real isolated OBS 32.2.0 with copied Colorway profile and hamburger,
mixer backside, collapsible sections and alternating list colors enabled:
XTest Ctrl+Alt+Shift+F12 sent with hamburger popup open wrote marker
and restored original File/Edit/View/Tools top-level bar, native Audio
Mixer and original list colors while OBS remained running. Compared SHA256
of copied rules.json before/after: identical
(`9874f7ade496183fb5d79a07f0302c22e4df161d416a0df88124a79c3a2023c7`).
Terminated isolated OBS, restarted with marker present: native UI loaded,
plugin log explicitly reported recovery mode, and native Tools menu had
Inspector/Panels disabled and *Resume UI customizations* enabled.
Clicking Resume cleared marker and immediately restored the hamburger,
mixer backside and list colors, still without changing rules.json.
A second XTest emergency chord while the Inspector window was open closed
that window, restored the native UI, wrote the marker and left OBS running.
The latest rebuilt module also restarted into safe mode with zero menu
augmentations and the same unchanged preference SHA256.

Limitations: the shortcut is scoped to OBS Qt focus (not global across
other applications); OS shortcut managers may intercept it. The built-in
Tools entry or marker-file fallback is supported. Emergency recovery does
not rewrite or reset native OBS workspace arrangements or external plugin
state. Stress across other platforms, complex preview tab configurations,
and runtime failure injection is unverified. The user's running OBS is
untouched and there is no push.

## Deployment checkpoint — native Audio Mixer backside installed (2026-11-21)

User requested Remote Desktop Commander after asking if the audio bus was done.
Confirmed the agreed native OBS patchbay existed in commit `0bdeeba`, but
installed OBS plugin remained a stale older binary from Nov 20. On yuzu-mint,
OBS 32.2.0 was closed, the current plugin rebuilt cleanly (`ninja: no work to
do`) and all 16 CTests passed. Preserved the installed binary at
`~/.local/share/aftermarket/rollback/obs-ui-augment.pre-audio-backside.4abebcf35892.so`
(sha256 beginning `4abebcf35892`). Used the repository's atomic
`scripts/install.sh` to install the current tested `build/obs-ui-augment.so`.
Verified destination bytes match the build (sha256
`b21716ac7a8f2cea275fe3448b96f8ef33616bc882d7873c4bfc31848879496b`).
Verified actual `rules.json` SHA256 was unchanged
(`ff8f1f55f824d437df1c9a17cfa178bad088d9e4f17dd1c1b61a11ec1ad54623`).
No OBS scene collection, preferences or active process was changed; plugin
will load when OBS is next opened. `mixerBackside` remains off by default:
enable through Tools → UI Augment Inspector → Panels, then flip Audio Mixer.
No push. This is native tracks 1–6 + monitoring, NOT an independent arbitrary
DSP/audio bus engine.

## Slice 27 — compact, draggable native Audio Mixer patchbay (2026-11-21)

Mat's real dock feedback: patchbay graph was much too large; it needed
drag-and-drop and an option to see all source connections. Inspected actual
`AudioPatchbay::Canvas`: fixed 54px vertical row spacing, 365px minimum
graph height, 310px minimum width, and click-only input.

TDD first: added failing test requiring graph minimum height <=170px instead
of 365px, source->track pointer drag independent of the currently selected
source, idempotent repeat drops, rejection of drops outside valid nodes,
and a visible-cable count / pixel-rendering test for Show all wires. Added
`ObsRouting::setTrack(uuid,track,connected)` using existing owned OBS source
refs and current native mixer mask, calling the public setter only if the
bit actually changes. The original track buttons still toggle and monitoring
remains untouched. Dragging to an already connected track is not a disconnect.
Backend is authoritative on every drop, so stale source UUIDs cannot redirect
edits. Qt tests passed with an injected set-track callback and precise
mouse press/move/release events.

Reworked the Canvas to a 240px minimum width, 18-32px adaptive vertical
step, compact node rectangles, <=166px minimum height for two sources, drag
preview and track hover feedback; source clicks still focus. Native Qt
QPalette colors drive all artwork. The optional Show all wires checkbox is
off by default and purely visual. Other source routes are drawn behind the
selected route with a legible theme-derived tint; selected routes render
last. Existing selection-specific track buttons and monitoring controls stay
accessible. Show all is session-only (not a new persistent rules key).

Real OBS 32.2.0/Colorway under an isolated Xvfb :112 copied profile:
after changing the patchbay in the rebuilt module, all six track targets
were visible in the short Audio Mixer dock; dragged Silent test source to
track 2 using actual XTest pointer press, move, release. The new cable
appeared and track 2 checkbox became checked. A normal OBS File → Exit
persisted Silent test `mixers=43` (tracks 1,2,4,6) from initial 41
(1,4,6); Tone test stayed `mixers=1`. Checked Show all wires and verified
that Tone test's route became visible alongside selected Silent test.
Updated screenshot `docs/screenshots/readme/mixer-patchbay.webp` from
the actual isolated OBS application. No external audio bus/engine added.
User OBS process remained running independently; no scene/recording changes
were made to the user's profile.

### Slice 27 deployment checkpoint (2026-11-21)

Full CTest suite: **16/16 passed**. Commit `386dca4`.
After real XTest drag in disposable OBS, normal OBS File → Exit saved
Silent test audio mixers mask **43**, confirming source-to-track 2 changed
the libobs state rather than only painting a connection. Visual inspection
showed all six destinations within the short mixer dock; the Show all
toggle revealed the second source's track 1 wire. Replaced screenshot in README.

The user's OBS `obs --verbose` remained running (PID 2851624); no session
was restarted, no scene collection or recording modified. Preserved prior
installed plugin at
`~/.local/share/aftermarket/rollback/obs-ui-augment.pre-compact-graph.b21716ac7a8f.so`.
Used atomic `./scripts/install.sh` to install verified module
SHA256 `4a7039100dc45f26919516915c31ac2cfcfbf22138453260ec98763bbea26408`
into the normal per-user OBS plugin path; installed module `cmp` matched
the tested build. Existing `rules.json` SHA remained
`b0286e2ec9e01ae6fc7d1ba29b688382ed0e41313c1bda70c3ad5edcbb0c0fbf`.
New graph will appear **after the user next restarts OBS**; running process
continues using its old, already-loaded module. No push.

## Slice 28 — coordinated theme-aware typography and selected-state polish (2026-11-21)

User requested a typography review with thinner set/selected states, then
corrected an overly narrow Audio Patchbay-only focus. This checkpoint
deliberately covers **several Aftermarket surfaces** rather than only the
most recently implemented widget.

Reviewed in the real Colorway theme and patched:
- Audio patchbay: selected source tint now subtle rather than opaque accent
  fill; 0.95px selected source outlines, 1.25px focused wires, 0.8px
  unfocused wires, 1.25px drag guide, finer target ports. Native theme
  button/text/highlight colors are blended rather than using fixed colors.
  Captions gain legibility, labels use differentiated native-font weights.
- Shared header-only `visual-polish.h`: a strictly Aftermarket-owned
  `FineStateToolButton` with a 1px highlight hairline in the selected
  state, restrained native-palette tint, normal weight text, and
  QStyle-provided focus rectangle. Used by patchbay track controls *and*
  native Studio Mode's Auto/Both/Program/Preview toolbar selections.
  Leaves source, panel and OBS-owned widgets/behavior untouched.
- Inspector: Mixer and Gradient headings are semibold, theme-relative
  size (+0.75pt where available) rather than hardcoded bold +2pt;
  target heading semibold. A dialog-scoped font-weight stylesheet prevents
  inherited all-bold themes from flattening the hierarchy; only font
  weight is specified, never font family, palette, background or border.
  This does not restyle application-level native menus.
- Studio Mode: title semibold, derived from theme size instead of 12px.
  Compact native Preview and Program title sizes derive from each original
  native QFont; use Medium weight rather than fixed DemiBold 12px.
- Dock face labels: Medium font weight from original theme font.
- Compact menu density: minimum row size tracks native QFontMetrics
  instead of fixed 16px, preserving the active font and native action
  handlers.

TDD red/green tests added for Inspector typography and scoped styling,
studio selection style and font-relative labels, dock label weight, font-
metric-sensitive compact menu height with restoration, and patchbay selected
state/tint/fonts. All 16 CTests passed (no new build warnings). A fresh
isolated OBS 32.2.0 Colorway runtime under Xvfb :113 loaded the module and
visually inspected the full mixer patchbay and Mixer Inspector page.
Screenshots updated/created:
`docs/screenshots/readme/mixer-patchbay.webp`,
`docs/screenshots/readme/inspector-typography.webp`.

Boundary: explicit per-widget theme QSS may still determine exact
font-face appearance; this pass intentionally does not override Colorway
typefaces or all OBS-owned checked/list states. Verification is OBS 32.2.0
on the isolated Colorway profile, not every theme, device or DPI.
Native audio routing, scene collections and preferences are unchanged.
The user's existing OBS process stayed running.

### Slice 28 verified local install (2026-11-21)

Checkpoint commit `40466b7`; full 16/16 CTests passed, isolated OBS
Colorway Inspector and Audio Mixer visually inspected. The prior local
module was saved as
`~/.local/share/aftermarket/rollback/obs-ui-augment.pre-typography-polish.4a7039100dc4.so`
before running the existing atomic `scripts/install.sh`.
Installed module matches the tested build byte-for-byte, sha256
`11ef6232c9e9a78e15938947948e8ae0cd26fa2a86dbba7f7ff159e5bf53adf9`.
The user `rules.json` SHA256 was unchanged
(`b0286e2ec9e01ae6fc7d1ba29b688382ed0e41313c1bda70c3ad5edcbb0c0fbf`).
The actual user OBS process stayed running as PID 2851624, with its existing
in-memory plugin; it needs a voluntary OBS restart to load this update.
No repo push or scene collection changes.

## Slice 29 — OBS routing diagnostics and hover signal trace (2026-11-22)

Outcome: add read-only source-health visibility and temporary signal-path
inspection to the existing compact Audio Mixer backside. The native route
model now includes OBS source muted, enabled and audio-active flags, read
using `obs_source_muted`, `obs_source_enabled`, and
`obs_source_audio_active` inside the existing libobs enumeration. These
flags are not signal-level meters. Source cards show small M/Off markers,
muted/disabled existing cables render in the native palette as subtler
dashes without removing their tracks, and a selected-source diagnostics
line reports tracks 1–6, monitoring, mute/disabled and OBS audio-active
state. Hover a source to focus its routes, or hover a destination track
to reveal its actual incoming wires even with Show all wires off.
Hover clears on leave; focus, selection, stored Show all setting, and
live scene audio remain unchanged until explicit existing track/monitor
actions occur.

Verification: RED source contract failed to compile without new flags,
then RED UI regression failed on missing diagnostics label. GREEN
component regression covers source and track hover including real rendered
pixel differences, tooltip state, clearing on leave, real-time state
refresh, and zero backend writes on inspection. New native libobs test
creates a real dummy OBS audio source in its own process; verifies
muted/disabled/audio-active state, monitor-only, persisted track mask,
idempotent link creation, rename stability by UUID, and stale-target
rejection. Full Qt/native CTest: **17/17 passed**. Isolated OBS 32.2.0
launch in a temporary XDG profile loaded and initialized the rebuilt
module successfully while the user's real OBS process continued
uninterrupted. Did not exercise a real populated Audio Mixer backside
during that clean-profile smoke test; broad theme/Qt version and live
signal-level behavior not claimed. No atkAudio plugin DSP or private
user scenes/configuration were changed.

Scope boundary: this is OBS's ordinary six output tracks and native source
flags, not atkAudio PluginHost2's internal VST/MIDI graph or a second
audio engine. Review and licensing note: atkAudio v0.36.3 source is
AGPL-3.0; conceptual behavior was assessed without copying code.

### Slice 29 verified native installation (2026-11-22)

- Committed as `c94b19e` on current `main`; did not push. Working tree clean.
- Updated the installed native OBS 32 module via the existing atomic
  `scripts/install.sh` without terminating or restarting the user's live
  `obs --verbose` session (PID 2908069 at install).
- Preserved the previous binary at
  `~/.local/share/aftermarket/rollback/obs-ui-augment.pre-routing-health.11ef6232c9e9.so`.
- Installed file and tested build SHA-256 match exactly:
  `65666a050f4abdcc480d5966722f1c9da092786c3a483c24dceb7d8c192eaf50`.
- Existing `rules.json` SHA-256 remains
  `b0286e2ec9e01ae6fc7d1ba29b688382ed0e41313c1bda70c3ad5edcbb0c0fbf`.
- Current running OBS continues using its already-loaded module. The new
  behavior becomes active on a voluntary next restart; no scene or audio
  changes were made during this installation.

## Slice 30 — native Action Strip, status, owner-aware hotkeys, bounded dock retry (2026-11-22)

User accepted ideas from StreamUP's actual code review and reminded us of
Timeline's existing Macro Strip. Inspected CURRENT ~/loam/timeline
macro-strip-dock.cpp, macro-button-model.cpp and hotkey-catalog.cpp and
the relevant StreamUP source. Reimplemented the design patterns in Aftermarket
without importing code, persisting into Timeline files, or creating a
cross-plugin runtime dependency.

Features:
- Opt-in ActionStrip at native QMenuBar top-right corner, working with
  hamburger or classic menus. Versioned, atomic, validated
  plugin_config/obs-ui-augment/action-strip.json; defaults to empty/off;
  refuses bad entries rather than dropping old valid items. Keeps the
  original OBS-owned corner widget identity, and restores that widget
  on teardown.
- Live status items: recording/streaming flags, elapsed recording/streaming
  clocks, CPU, FPS, stream output dropped frames, distinct render-missed
  frames, stream and recording bitrates. One 1Hz shared refresh; 5-second
  cached native hotkey discovery. Elapsed time uses monotonic clocks and
  native frontend start/pause/unpause/stop events; unknown time for
  pre-existing outputs remains --:-- rather than invented duration.
- Searchable owner-aware native hotkey picker (frontend, source by UUID,
  output, encoder, service). Persisted hotkey:v1 identity includes
  registering owner. Exact unique matching prevents ambiguous or missing
  hotkeys from operating on other sources. OBS routed press/release executes
  the original registered callback.
- Actual native dock visibility toggles (not fake panels), checkable theme
  outline, inline mouse drag-to-reorder, right-click rename/move/remove,
  separator, stretch spacer and editor dialog. Flexible overflow menu
  activates on constrained bars. Theme-derived Qt palette and font;
  natural minimum item widths; dynamic corner repositioning prevents
  clipping when a longer hotkey is added.
- Bounded cancelable late-dock retry (8 attempts, 2s interval) specifically
  for the already-existing native Audio Mixer backside. No secondary
  dock manager or native workspace migration.
- New Inspector Action strip tab and native Tools -> Aftermarket: Action
  Strip editor. Emergency key hides customizations, retains desired
  enabled preference and saved items; explicit Resume reattaches the
  strip while restoring original native menus and dock identities.

TDD: three new tests action-strip, native-action, dock-attach-retry,
updated inspector test. Covers QMenuBar original corner recovery, safe
teardown/recreate, model persistence/reorder, Qt actual drop events,
narrow-to-wide overflow action routing, source registerer uniqueness,
record/stream clock with pause, exact native dock toggle, retries/cancel.
Full CTest: 20/20 PASS, existing unrelated knob-test AutoMoc warning.

Real isolated OBS 32.2.0/Colorway using disposable Xvfb :114 profile:
displayed native hamburger and live status on same top bar. Toggle Mixer
hid/revealed original OBS dock. Opened editor via original Tools submenu.
Hotkey chooser created owner-aware Disable Preview binding; activating
it produced OBS's real 'Preview is currently disabled' screen.
12-item crowded bar at 860px width displayed a functioning overflow
menu with extra native OBS status values; no crushed last button.
Emergency Ctrl+Alt+Shift+F12 restored classic native menus and mixer
while writing marker and preserving action-strip enabled JSON; a
separate isolated OBS restart stayed in safe mode. Resume restored
hamburger and action strip with the saved items. Previously found Qt
hidden menu-bar corner on resume reproduced in a failing test and
fixed in both Qt and the live OBS copy. Screenshot saved as
docs/screenshots/readme/action-strip.webp, other test screenshots
remain under build/action-strip-smoke/.

No replacement Scenes list, new mixing engine, arbitrary dock relocation,
or StreamUP/Timeline state modification. Output clocks cannot reconstruct
unknown elapsed time before the plugin observed the start event.
Source/plugin uniqueness is enforced, so indistinguishable hotkeys remain
disabled. Broader cross-platform/theme/DPI validation remains open.
No user OBS scene collection was changed and no upstream push.

### Slice 30 verified local deployment (2026-11-22)

- Feature commit: ef2dc5e. Full CTest 20/20 passed, and real isolated
  OBS 32.2.0/Colorway checks covered strip display, overflow in an 860px
  window, native Mixer hide/show, owner-aware Disable Preview hotkey,
  Tools/Inspector editor and emergency/restart/resume behavior.
- With no user OBS running, installed the tested binary via the repository's
  atomic scripts/install.sh; destination bytes match build/obs-ui-augment.so.
  Installed SHA-256: e14f75bff1c8944576136881301341a27b2d22606dbc1cb6a167e94aa1150ba7.
- Preserved the previous installed plugin, SHA-256 prefix 65666a050f4a, at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-action-strip.65666a050f4a.so.
- Confirmed the user's rules.json SHA-256 remained exactly
  b0286e2ec9e01ae6fc7d1ba29b688382ed0e41313c1bda70c3ad5edcbb0c0fbf.
  Their action-strip.json was absent both before and after installation:
  the feature is opt-in, with an empty item list when first opened.
  No user OBS scene/recording/route changes, no user OBS process changes,
  no external push. It will load on the next ordinary OBS launch.

## Slice 31 — native AudioHub Monitor output endpoint (2026-11-22)

Intent: Aftermarket's native Audio Mixer backside/AudioHub already supported
three OBS source monitoring modes through a dropdown, but its visual patchbay
only represented six native output-track assignments. Add a distinct Monitor
destination, not a fabricated track 7 or a secondary audio engine.

Behavior: a pinned MON output jack in the graph header (visible in the short
stock OBS mixer dock), plus a theme-aware checkable MON output button alongside
tracks 1–6. The six numbered endpoints and native mixer masks retain their
previous positions and semantics. Graph cables now render the native
monitoring route when per-source OBS monitoring mode is not Off. Hover
focus and Show all wires include the monitor route; MON hover reports source
counts and explicitly distinguishes it from Track 7. Click graph MON or the
button to toggle the selected source between Off and Monitor and Output;
drag any source to MON to connect idempotently without changing existing
Monitor Only or any of its assigned track bits. The existing 3-mode dropdown
remains the exact control for Off, Monitor Only and Monitor and Output,
synchronized from real OBS state. All routing uses the existing
ObsRouting::setMonitoring(uuid,mode) with UUID checks.

Safety: connecting to MON defaults to Monitor and Output rather than Monitor
Only, so the operation does not silently suppress ordinary output. OBS
Settings > Audio > Advanced owns the Monitoring Device. Monitoring can
create echo/feedback when monitored device is captured; tooltip and README
explain that. Monitor Only suppresses normal program output even if track
assignments remain visible as wires. No separate destination device, internal
mixing engine or libobs source was created.

TDD: RED new connectMonitor method failed compilation; initial UI regression
failed under original 170px dock minimum when MON was introduced as a
seventh scrolling row; GREEN after pinning MON into the graph header and
preserving six-track row geometry. Updated Qt test covers real QMouseEvent
source-to-MON drag, idempotent re-drag, MON node click twice, checked
indicator sync, native dropdown and Monitor Only preservation, unknown UUID
rejection, unchanged mixer masks, responsive graph minimum and actual cable
render pixel changes. Full CTest: 20/20 PASS; no unrelated change.

Real isolated OBS 32.2.0 (Colorway theme), disposable Xvfb display :115 and
copied XDG/OBS profile, exact compiled plugin SHA-256
ba12c4f507c8b29247e82f7e43ab2e9e57377d16e674d8854a592c4084cb6691.
Native Audio Mixer backside visibly displayed MON at graph header even with
short graph viewport. Clicking MON on the selected Silent test source changed
real OBS monitoring mode Monitor Only -> Off -> Monitor and Output in the
source dropdown and diagram, without changing tracks 1,2,4,6. That test
source was muted; audible playback to a physical device is NOT verified.
Screenshot: docs/screenshots/readme/audio-monitor-output.webp. Full isolated
screenshot trail under build/monitor-output-smoke. User's running OBS scene
collection and audio devices were not touched. No upstream publication.

### Slice 31 verified local deployment (2026-11-22)

- Source feature commit: 819f676. Full CTest 20/20 passed.
- Exact tested and installed binary SHA-256:
  ba12c4f507c8b29247e82f7e43ab2e9e57377d16e674d8854a592c4084cb6691.
  Isolated OBS 32.2.0 loaded that exact binary; clicked live MON output
  and observed native monitoring state update in its disposable profile.
- Installed using repository's atomic scripts/install.sh, not touching the
  user's ongoing OBS PID 3118186, which stays on its previously loaded
  module until the next voluntary restart.
- Previous installed binary preserved unchanged at:
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-monitor-output.e14f75bff1c8.so.
- Existing user rules.json SHA-256 unchanged:
  b0286e2ec9e01ae6fc7d1ba29b688382ed0e41313c1bda70c3ad5edcbb0c0fbf.
  Existing action-strip.json SHA-256 unchanged:
  0585e96a5a4f4b702372062a1a78b245a59424350a0a86d4b6c4a803fa192ced.
- Temporary Xvfb :115 and isolated OBS stopped. No live user OBS routing,
  scene collection, monitoring devices, recording or process was changed;
  no push. Physical monitoring-device audibility was not tested.

## Slice 32 — AudioHub graph simplification and native Audio Mixer front controls (2026-11-22)

User screenshot showed a misaligned Tracks header, duplicated source selector
and output button row, MON text, verbose diagnostics, and a desire for real
activity dots plus per-source pan/sync offset with optional knobs. This
checkpoint covers the graph AND mixer front, not only the last changed widget.

- Backside AudioPatchbay retains UUID-authoritative native OBS route and
  monitoring callbacks and hover/drag interactions. Removed the redundant
  source dropdown, lower 1–6/MON button row and text diagnostics/status
  messages. Graph source nodes themselves select; the native 3-mode
  monitoring dropdown remains a selected-source control, now labelled
  Monitor, and the right heading is Outputs. Headphone output is drawn as
  a Qt vector, not a fragile font glyph. No hardcoded widget colors.
  Measured source and output status dots now use a scoped libobs volmeter
  per UUID (ObsSignalLevels), storing atomic peak magnitude and sample
  timestamps and ignoring stale/unknown signals; output dots aggregate
  active unmuted, enabled, routed sources and respect Monitor Only.
  The graph never represents source-enabled state as proof of sound.
- Original OBS Audio Mixer front preserves VolumeControl, native fader,
  mute and monitoring controls. Added per-source Pan (OBS balance [0,1])
  and precise Sync offset (millisecond field mapped to native OBS
  nanoseconds) into each native vertical VolumeControl layout. Optional
  Knobs presentation replaces horizontal pan slider with themed QDial
  and adds a coarse ±2000ms sync dial while retaining exact sync input.
  Compact two-row layout was revised after the **real isolated OBS**
  mixer showed 81–88px-wide VolumeControl columns; first attempt had
  a 0px slider height, fixed by explicit 20px slider and 23px spinbox
  hit targets with reversible 48/57px row heights.
  NativeAudioSettings only matches valid audio UUIDs, rejects invalid
  edits and disables pan for mono. FrontAudioControls matches the native
  VolumeName labels to UUID-backed sources, rejects ambiguous names,
  readbacks external OBS edits, writes through native libobs setters,
  and removes every plugin-owned addition on detach.
- Knob presentation stored separately via QSaveFile in
  plugin_config/obs-ui-augment/front-audio-controls.json, not in OBS
  scene/routing data. Successful native changes schedule a **coalesced
  320ms obs_frontend_save()** request; native readbacks never save.
  The backing OBS project persistence path is source-of-truth and is
  not replaced. NOTE: In isolated Xvfb OBS, UI wheel changes were
  displayed (0ms->10ms->30ms), and setter save-request callback behavior
  is test-covered, but the inspected scene JSON did **not** change.
  This is an explicit unresolved **end-to-end on-disk persistence
  verification gap**, not evidence of verified persistence in the user's
  normal OBS session. The local test profile appears to use a different
  source file than the direct edited JSON (log still referenced the
  original tone.wav after JSON was changed). Do not claim real saved
  pan/offset values until normal-profile validation proves it.
- DockFaces now supports a removable front-only header accessory Knobs
  toggle, shown only while the front face is active. FrontAudioControls
  resets before DockFaces restores the exact native mixer widgets in
  emergency or unload. The existing alternate AudioHub face remains
  fully reversible.

TDD: a complete replacement AudioPatchbay regression was RED until old
controls were removed and SignalProvider/graph UI implemented; focused
Qt test covers no duplicate widgets, active and inactive signal
provider readings, native headphone routing, hover/selection, missing UUIDs.
New FrontAudioControls Qt test was RED until controls, external sync,
both presentation modes, model writeback, exact native preservation,
narrow-90px layout and coalesced save-request hook were implemented.
Native libobs obs-routing regression verifies balance and nanosecond
sync-offset setters and readback, invalid UUIDs, source rename.
Updated DockFaces regression verifies reversible header accessory and
front/back visibility.

Real isolated OBS 32.2.0, Colorway theme, copied disposable XDG profile on
Xvfb :116. Captured graph routing screenshot with actual Tone test
metered activity: a source and routed output dot lit after unmuting
the tone, while Silent test stayed dim. Front screenshots demonstrate
usable pan and sync sliders and Knobs mode in 81–88px native mixer
columns. Tested emergency Ctrl+Alt+Shift+F12 from the front: the entire
custom UI and source adjustments disappeared and the original mixer
returned while OBS remained running. Byte-for-byte SHA256 of copied
rules.json, action-strip.json and front-audio-controls.json were
identical before and after emergency; safe-mode.flag was written.
Screenshots: docs/screenshots/readme/mixer-patchbay.webp and
docs/screenshots/readme/audiohub-front-knobs.webp.

No user OBS scene, settings, recordings or audio routes touched, no
physical audio output proof and no upstream push.

### Slice 32 verified local installation (2026-11-22)

- Source commit: ddd3f8a. Full CTest: **21/21 pass**, zero new warnings.
- Installed tested binary via repository atomic scripts/install.sh; installed
  /home/myrqyry/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so
  matches built SHA256 00be17a62ce0243a94b0de005ad54dcfc801c0a1745895d61ab1ea6e5f1975dd.
  Prior version backed up byte-for-byte to
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-audiohub-redesign.ba12c4f507c8.so.
- Actual user OBS pid **3420671** (obs --verbose) was NOT restarted or
  modified; it continues running its previously loaded module until the
  user voluntarily closes/reopens OBS. Old vs new compiled module SHA
  differ as expected.
- User rules.json SHA unchanged:
  b0286e2ec9e01ae6fc7d1ba29b688382ed0e41313c1bda70c3ad5edcbb0c0fbf.
  User action-strip.json SHA unchanged:
  0585e96a5a4f4b702372062a1a78b245a59424350a0a86d4b6c4a803fa192ced.
  User front-audio-controls.json was absent before and after install;
  it is created only when the user changes knob presentation.
- Disposable test OBS / Xvfb :116 terminated. No user OBS scenes, routing,
  levels, recordings or monitoring devices touched; no upstream push.
- Still open: end-to-end verification that a pan/sync edit is durably
  persisted to OBS's actual scene JSON. Native libobs setter/readback,
  debounced frontend save request and UI redraw tested; isolated profile's
  collection file did not reflect the test adjustment. Do not silently
  promote this to a verified live persistence claim.

## Slice 34 — AudioHub circular destinations and source icons (2026-11-22)

Follow-up from user's annotated screenshot of the narrow native Audio Mixer
backside. Requested four visual/interaction corrections to the previously
implemented AudioHub: move measured activity dots to the right edge of source
cards, add source icons, remove the Outputs text label and bottom Monitor
dropdown, and make all six track and headphones destinations circular.

Implementation:
- Existing libobs ObsRouting::list now carries each source's actual registered
  unversioned OBS source ID into RouteSource::sourceType; the ID is included
  in RouteSource equality so native source-type changes repaint. Qt-palette
  pictograms classify registered IDs for browser, media/FFmpeg/VLC, mic/input
  capture, output/desktop capture, and an audio waveform fallback for plugin
  sources including TTS. No source names are parsed, and no fixed icon colors.
- Source activity dots move to the RIGHT of the source card (left glyph,
  centered/elided label, right measured-signal dot); the original cable
  connection pin remains outside the right edge and distinct. Each output
  activity dot also sits outside its circle on the RIGHT.
- Outputs 1-6 and the headphones monitor are drawn as real 28px diameter
  circles; hit-testing checks radial distance instead of a bounding square.
  Idle rings blend QPalette::Mid with QPalette::Text for visibility across
  dark/light themes rather than hardcoded Colorway colors. Hover/focus,
  selected-route drawing, click-to-toggle, source drag-to-connect and Show
  all wires remain unchanged.
- Removed the in-canvas Outputs heading and the entire bottom Monitoring
  row/dropdown. The original OBS three monitoring modes remain reachable
  by RIGHT-clicking the headphones circle: Off, Monitor Only, Monitor and
  Output, with the current OBS mode checked. Normal LEFT-click still toggles
  Off / Monitor and Output. Mode state is synchronized on each source
  selection/OBS refresh.
- Important real-OBS regression: an initial right-click implementation on
  QMouseEvent showed OBS's unrelated native Audio Mixer context menu because
  Qt separately emits QContextMenuEvent. Reproduced as RED test with an
  unaccepted QContextMenuEvent, then GREEN by overriding the canvas
  contextMenuEvent and accepting it only for the headphones circle. Other
  right clicks remain native.

Verification:
- Updated Qt AudioPatchbay test covers absence of old dropdown/labels,
  source-ID icon classification, live glyph pixel change, right-side signal
  pixel changes, truly round node pixels and corner click rejection,
  all native drag/click/hover routes and meters, monitor mode action
  checked state, explicit Qt QContextMenuEvent acceptance, stale-source
  rejection. Updated libobs routing test checks sourceType returned from
  native unversioned source ID.
- Full CMake build and CTest 21/21 PASS, no build warnings. Source diff check clean.
- Isolated OBS 32.2.0 on disposable Colorway profile and Xvfb :117
  (build/audiohub-circle-smoke), user OBS untouched. Real screenshot shows
  source icons at left, measured dots at right, clearly ringed circular
  destination nodes, no Outputs heading/dropdown. Clicked Tone test source,
  highlighted its original native Track 1 route. Right-click on the native
  headphones circle opened the correct 3-mode context menu (not OBS generic
  mixer menu); clicked Monitor Only and verified it was checked on reopen.
  Ctrl+Alt+Shift+F12 emergency restored the real native mixer with
  original strips and left the disposable OBS process running.
- README descriptions updated and screenshots:
  docs/screenshots/readme/mixer-patchbay.webp,
  docs/screenshots/readme/audiohub-monitor-menu.webp.

Boundary: No new monitoring device or track, no changes to OBS audio source
values, no live user OBS UI/scene/routing edits, no publication. Physical
audio delivery is not inferred from UI signal dots. Pan/sync persistence
gap from Slice 32 is unrelated and remains open.

### Slice 34 — verified local installation (2026-11-22)

- Implementation commit: 0b63e67; full CTest 21/21, no build warnings.
- Atomic scripts/install.sh updated the installed plugin with binary SHA256
  0b6af0a9b9c49b5c154822d7cf9c3f413f5788de85d8edf463d8457ba2e35f26,
  byte-for-byte matching the tested build.
- Previous plugin backed up unchanged at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-audiohub-circle-icons.00be17a62ce0.so
  (previous SHA256 00be17a62ce0243a94b0de005ad54dcfc801c0a1745895d61ab1ea6e5f1975dd).
- User's actual OBS PID 3524994 stayed running throughout and is still using
  its already-loaded old module until a voluntary OBS restart. All three
  settings files (rules.json, action-strip.json and front-audio-controls.json)
  had unchanged SHA256 values before and after installation. No user's
  scene, audio, status, mixer output, recording or monitor routing was changed.
- Isolated OBS and Xvfb :117 stopped. Repository remains local only; no push.

## Slice 35 — controls IN the native dock title bar, and truthful signal dots (2026-11-22)

User requested work on dock header buttons and status dots, then corrected
an important ambiguity: buttons belong in the **actual QDockWidget title bar**
alongside OBS's existing undock action, *not* an Aftermarket-owned second
"Front / Routing" header row. Preserve this requirement for future passes.

- DockFaces now hosts **direct child DockHeaderButton** controls in the real
  Audio Mixer dock title region: presentation Knobs toggle, reversible
  front/back face switch, and optional previous/next tab buttons. The
  extra internal content-area header was removed. OBS's true dock title,
  QDockWidget::titleBarWidget identity, native paint/drag region, native
  float/close hit areas, original fader widget, QDockWidget features,
  toggleViewAction and tab management remain owned by OBS.
- Custom 20x18 glyph controls have palette-derived normal/hover/checked
  states, accessible names and tooltips. Qt's SE_DockWidgetTitleBarText
  informs horizontal placement and real native content top defines
  vertical placement; buttons yield to long titles and narrow docks.
  The face switch has highest priority, then front-only Knobs, then
  tab arrows as an optional pair if space permits. On floating or
  vertical-title docks, no extra overlay is shown; platform decoration
  takes precedence. Dock resize, title changes, palette/style changes,
  docking and tab changes schedule repositioning.
- The first attempt put a translucent QWidget **over** the title bar,
  which rendered a black rectangular gap in the real Colorway/Xvfb
  screenshot, despite passing the Qt unit test. Removed the wrapper
  entirely: buttons are direct dock children with no background surface.
  Confirmed a screenshot with the real "Audio Mixer" title visible,
  the two Aftermarket buttons, and the original native undock icon
  side-by-side. Real pointer clicks on the FACE icon opened AudioHub
  and returned to the native mixer. Pointer clicks on the Knobs icon
  toggled the isolated front-audio-controls.json preference true/false.
  No custom "Mixer" or "Routing" row exists inside dock content.
- Source/output activity dots now distinguish live measured signal
  (filled highlight), measured silence (ring with center point),
  muted/disabled (slashed ring) and unknown/stale/inactive meter
  (unfilled ring). Each uses active Qt palette colors; source and
  output dots are separated from connection ports. Output aggregation
  respects source monitor-only routing and prioritizes Active, then
  Unknown (if any unmeasured routed source), then known Silent,
  then Muted. This avoids falsely labeling a destination silent or
  entirely muted when it contains an unknown source.

TDD:
- RED dock-faces-test on missing direct-title-area controls; GREEN after
  moving from owned internal header to actual QDockWidget title.
  Tests assert direct dock parent, in-title geometry, no second
  internal row, QDockWidget original title widget/features/toggleView
  identity, front/back check state, color response, tab navigation,
  long-title safety, floating-dock hiding/redocking and exact detach.
- RED AudioPatchbay tests on missing ActivityState, unknown/inactive
  falsely displayed as silence, and mixed unknown+muted output
  incorrectly displayed as muted; GREEN with state semantics.
  Additional test verifies drawing follows changed highlight palette.
- Full CMake build and CTest **21/21 PASS** with no compiler warnings,
  git diff --check clean.
- Real isolated OBS 32.2.0 with Colorway theme on disposable Xvfb :118:
  tested true dock titlebar placement beside original undock action,
  pointer face flip to/back from AudioHub, pointer knob toggle
  updating disposable configuration and original native controls,
  source/output activity states with test tone, and no black rectangle.
  Screenshots refreshed:
  docs/screenshots/readme/mixer-patchbay.webp and
  docs/screenshots/readme/audiohub-front-knobs.webp.
  Test instance was later stopped while the user's own OBS session
  was independently restarted; do not claim an end-to-end emergency
  key result from that interrupted attempt. Qt emergency-recovery
  test still passed, and DockFaces detach restores native identity.
- No user OBS scene/routing/settings changed, no production process
  restarted by our test commands, no upstream push. The separate
  native pan/sync on-disk save verification gap remains unresolved.

### Slice 35 — verified native-title installation (2026-11-22)

- Feature checkpoint: 084f135. Full CTest **21/21 pass**, no compiler
  warnings. Original OBS 32.2.0/Colorway checked by real GUI clicks and
  screenshot; exact final built SHA256
  41920d1b9165bc5546f524952a79a74dd96abe1b1fced7c50cb7649ffdbded20
  was subsequently loaded successfully in isolated OBS on Xvfb :118.
- Installed through the repository's atomic scripts/install.sh.
  Installed binary byte-for-byte matches the final built SHA256 above.
  Previous binary SHA256
  0b6af0a9b9c49b5c154822d7cf9c3f413f5788de85d8edf463d8457ba2e35f26
  preserved in
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-native-dock-title.0b6af0a9b9c4.so.
- All user configuration SHA256 hashes for rules.json, action-strip.json and
  front-audio-controls.json remained unchanged. User's live OBS PID
  3601543 was not restarted or changed by installation; it retains its
  previously loaded code until the user voluntarily restarts OBS.
  Disposable OBS and Xvfb :118 terminated. No upstream push.

## Slice 36 — passive, theme-aware icons beside native OBS dock titles (2026-11-22)

User request: add icons to the titles of **each** dock, following earlier
placement of Mixer/Routing and Knobs buttons directly in the real OBS dock
title bars. Do not create another internal header, change dock titles, replace
Qt title painting, interfere with native undock/close hit targets, or disturb
the user's scene/layout.

Implemented new DockTitleIcons manager (src/dock-title-icons.{h,cpp}),
initialized in startCustomUi before DockFaces and removed on stopCustomUi
after DockFaces. It attaches transparent-for-mouse, nonfocusable,
Qt-palette-colored 14px vector glyphs directly to native QDockWidget
children. Icons are drawn immediately **after** the native title text.
QDockWidget titleBarWidget, windowTitle, features, toggleViewAction,
native title painter and drag/float/close semantics remain unchanged.
Icons classify actual dock object IDs where available, then displayed titles:
Scenes (stacked frames), Sources (linked nodes), Audio Mixer (faders),
Transitions (bidirectional arrows), Controls (toggle), Preview (monitor),
Chat (speech bubble), Browser (globe), and a generic panel fallback.
This supports third-party docks without assuming their identity.

Automatic main ChildAdded scanning discovers newly created plugin docks.
A dock name change updates the glyph classification; font, theme, style,
title, parent dock resizing and visibility trigger refresh. If the Qt
native title region has 21 or more free pixels, use a 14px icon; 14-20
free pixels use 10px compact artwork; otherwise hide rather than cover
native text/float/close actions. Floating, vertical-title, no-content,
hidden/tabbed, and custom title-bar docks are skipped. The existing
DockFaces mixer title controls reserve space after any visible title
icon, avoiding icon/button overlap.

TDD / verification:
- RED test for missing feature and classifier, then GREEN. Additional RED
  when plugin dock was renamed from generic to Twitch Chat but kept the
  previous generic glyph; GREEN after automatic glyph kind refresh.
  Additional RED/GREEN for 10px adaptive icon availability.
- New dock-title-icons-test covers each native dock role/fallback,
  distinct glyph pixels, palette-based repaint, true native title
  identity, transparent mouse behavior, title/text/controls geometry,
  existing Audio Mixer face-toggle coexistence, auto discovery of
  late-added plugin docks, rename classification, long-title overflow,
  floating/redocking, custom title bar precedence, and exact teardown.
- Full CMake build + **22/22 CTest PASS**, no new compiler warnings,
  git diff --check clean. The previous 21 test suite grew by one test.
- Loaded the EXACT SHA256
  886fc1295e87c1ca32cec87ed47b01ba684a136855482c9ccff1706ebb318d14
  in a separate real OBS Studio 32.2.0 instance on disposable Xvfb :119,
  copied Colorway profile with no user settings mutations. Screenshots
  show distinct icons beside native Scenes, Sources, Audio Mixer, Controls
  and show AudioHub face switch into and out of the same titled dock.
  Scene Transitions was too narrow in that OBS dock arrangement to show
  its icon without colliding with native undock control, so it hides;
  wider docks can show it. Screenshot:
  docs/screenshots/readme/dock-title-icons.webp.

No user OBS scene, audio state, saved layout, recording, or settings altered.
The feature is default-on as requested while Aftermarket UI is active,
and its entire decorator is removed on emergency stop/unload.
No independent user toggle or per-dock customization was added, and
no upstream push is implied.

### Slice 36 — verified local deployment (2026-11-22)

- Feature commit: 89905a0; all **22/22 CTest** passed after the adaptive
  14/10px title icon adjustment; no compiler warnings on final build.
- Verified exact SHA256 886fc1295e87c1ca32cec87ed47b01ba684a136855482c9ccff1706ebb318d14
  loaded in isolated OBS 32.2.0, with native Audio Mixer title and face
  switch still working. Installed this exact binary by repository's atomic
  scripts/install.sh.
- Previous installed binary SHA256
  41920d1b9165bc5546f524952a79a74dd96abe1b1fced7c50cb7649ffdbded20
  preserved byte-for-byte at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-dock-title-icons.41920d1b9165.so.
- All three user config file hashes were identical before/after installation:
  rules.json, action-strip.json, front-audio-controls.json. No user OBS
  process was running during this install; none was started or stopped.
  Disposable OBS and Xvfb :119 terminated after verification. No push.

## Slice 37 — dock icons BEFORE native title text (2026-11-22)

User correction: icons must appear **left of each dock title**, in the
familiar icon–label order of OBS context menus, not appended after titles.
This is a correction of Slice 36 placement, not an invitation to replace
native title bars or change persistent dock names.

Findings: native Colorway/QSS QDockWidget title painting ignores
QProxyStyle::drawControl edits to QStyleOptionDockWidget.title and .rect,
and ignores a direct per-dock CSS padding-left override. Those paths were
tested with real OBS 32.2.0 / Colorway in a separate Xvfb :120 disposable
profile and visually FAILED: the text still overlapped the left glyph.
The reliable Qt native painter path is to add *temporary visual leading
spaces* to its on-screen windowTitle. Preserve the original verbatim in
DockTitleIcons (originalTitles_), track exact applied text
(displayedTitles_) and preserve original toggleViewAction labels
(originalActionLabels_). The source objectName, titleBarWidget, close/
float controls, state, font, palette and native painter are untouched.

Current behavior: 14px/10px palette-based vector glyph drawn at the left
of the Qt title text region; QFontMetrics computes enough leading display
spaces for icon+gap; the actual native title text then starts after the icon.
The OBS Docks menu QAction stays the **original unpadded label** (verified
from a real menu screenshot, not just a fake test). External source/plugin
renames update the original-title record without accidental prefix
accumulation; title change notifications generated by Aftermarket itself
are ignored even if delivered later. Layout refreshes cannot double-prefix.
When there is no available room, or on hidden/floating/custom title bar,
the glyph hides and original title is restored. On plugin unload or
emergency Ctrl+Alt+Shift+F12 the exact original titles are restored and
glyphs removed; user configs and existing OBS dock settings are unchanged.
This transient display-title spacing is a deliberate, reversible
compatibility mechanism, not a lasting rename. Keep it explicit in docs.

Tests: TDD RED for left-of-text placement/text reservation, then GREEN
after replacing ineffective QProxyStyle. RED regression on repeated
refresh/external rename and teardown lost original title; fixed event
filter recognition of delayed self-generated QEvent::WindowTitleChange.
New tests ensure original Docks toggle labels, external plugin renames,
no accumulated prefix after eight refreshes, long-title safety,
floating/custom-title precedence, distinct glyphs/palette changes,
native titleBarWidget identity and precise restoration on teardown.
Real Colorway/Xvfb :120 screenshots compare before/after; final shows
icon → space → native title, with genuine color/theme rendering.
Native Docks menu screenshot shows unpadded Scenes/Sources/Audio Mixer.
Real isolated OBS emergency recovery restored default titles and removed
all icons while OBS remained running; safe-mode.flag written, three
copied config SHA256 values unchanged before/after.
Screenshot to README: docs/screenshots/readme/dock-title-icons.webp.

User OBS process PID 3638459 was not touched during isolated tests.
No frontend native menu, dock objectName, saved layout, scene, stream,
source audio, or program settings were edited. No push. Prior separate
AudioHub pan/sync disk persistence gap remains unrelated and open.

### Slice 37 — verified local installation (2026-11-22)

- Feature commit: ad3a0f2. Full build and **22/22 CTest PASS**,
  no compiler warnings. The exact tested binary SHA256
  7ae1af78344da322cb181f5d0a65f30255bd0c6170776f7ed06d54bc9ccd7516
  was loaded in isolated OBS 32.2.0/Colorway and installed via the
  repository's atomic scripts/install.sh. Installed and built bytes match.
- Prior installed SHA256
  886fc1295e87c1ca32cec87ed47b01ba684a136855482c9ccff1706ebb318d14
  retained byte-for-byte at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-left-title-icons.886fc1295e87.so.
- User's live OBS process PID **3638459** remained unchanged and was not
  interrupted; it still holds the previously loaded plugin until the
  user voluntarily restarts. User rules.json, action-strip.json and
  front-audio-controls.json SHA256 all unchanged. No git push.
- Disposable Xvfb :120 and OBS were terminated after test. Working tree
  clean at feature checkpoint. The original dock title strings are
  restored on unload/emergency and Docks menu labels stay unpadded.

## Slice 38 — AudioHub below the native mixer, title overflow and compact two-orientation controls (2026-11-22)

User annotated a cramped real Audio Mixer screenshot: place AudioBus/AudioHub
at the **bottom**, move the hidden-channel/footer settings into a native-title
vertical-ellipsis menu, and refine both OBS mixer orientations with horizontally
aligned controls. This work remains inside the existing Aftermarket project,
`obs-ui-augment`; it does not belong to OverlayKit.

Implementation:
- DockFaces now preserves the exact original OBS AudioMixer widget as the
  **upper** half of a vertically draggable splitter and places the existing
  AudioPatchbay underneath, visible by default. The original title-region
  face glyph collapses/expands the bottom panel rather than replacing the mixer.
  The native widget and all of its signal, source and routing identities remain.
- DockHeaderGlyph::More provides a palette-aware vertical three-dot control
  in the real QDockWidget title. Its menu exposes AudioHub visibility, the
  pan/sync knob presentation toggle, the native **0 hidden** channel entry,
  mixer orientation, Advanced Audio Properties, Mixer options, and an editable
  per-source Pan/Sync submenu. Original OBS button signals and the native
  Options menu are reused where available; nothing invents a second mixer.
- FrontAudioControls preserves the native footer QToolBar identity and hides
  it only when the three-dot control is actually visible. The footer returns
  automatically when the title button disappears (floating, cramped or
  unsupported title geometry), and restores on detach/emergency unload.
  Unknown toolbars are not hidden. Narrow vertical VolumeControl strips use
  pan dial + precise milliseconds on one 30px row; wider and horizontal
  strips use one aligned horizontal row, with the presentation toggle in the
  overflow. Existing native faders, mutes, settings APIs and source UUIDs stay.
- The native vertical volMeterFrame, VolumeMeter and fader height constraints
  are **temporarily** compacted while AudioHub is open to reclaim unused
  tall-slider space (especially when the painted fader is a small rotary).
  Their captured original bounds restore on bottom-section collapse, switch to
  native horizontal mixer or teardown. No gain/monitor/track/scene values change.
  The AudioHub canvas remains scrollable when a dock is shorter than the whole
  six-track graph. No OBS fork or external DSP bus.

Verification:
- RED tests first for missing split/overflow and native-footer delegation,
  narrow 30px row, native vertical constraint compression/restoration; GREEN
  regressions cover exact widget identity, native controls, title placement,
  menu proxies, floating/narrow footer fallback, knob setting and source edits,
  vertical/horizontal mixer reflow, mouse hit regions, and teardown.
- Final CMake build clean (no compiler warnings), **22/22 CTests passed**,
  git diff --check clean.
- Real isolated OBS **32.2.0** / Colorway under separate Xvfb and disposable
  config: initial clipping of lower patchbay was observed and corrected.
  The resulting vertical view shows native rotary mixer, compact pan/sync
  strip, and bottom routing nodes; the patchbay scrolls on short docks.
  Real XTest pointer click at native title ellipsis opened the complete
  settings popup; a separate real click triggered OBS's native horizontal
  orientation and displayed horizontally aligned controls and bottom
  AudioHub. Two checked-in cropped optimized WebP screenshots:
  `docs/screenshots/readme/audiohub-bottom-menu.webp` and
  `docs/screenshots/readme/audiohub-horizontal.webp`.
- Local build SHA256
  `0d63bbad9ba0050d670e4d7dfc462f63a0d4da39454492323ac125e860ddef86`
  installed atomically at
  `~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so`;
  installed file byte-for-byte matches the tested build. Old binary preserved
  unchanged at
  `~/.local/share/aftermarket/rollback/obs-ui-augment.pre-bottom-audiohub.7ae1af78344d.so`.
  The user's actual OBS **PID 27607** stayed running and was not restarted by
  this installation, so it retains its previously loaded plugin until a future
  OBS restart. All three live config files (rules.json, action-strip.json,
  front-audio-controls.json) retained exact pre/post SHA256 hashes.

Boundaries: Native OBS options-submenu *activation*, per-source change
persisted through an actual user's OBS restart, source-add/rebuild geometry,
other platforms/themes, and physical audio delivery were not claimed as
end-to-end proven. The pre-existing pan/sync native disk-persistence gap
remains separate and open. No scene/audio routing or user's current profile
was edited, no user process restarted, and no GitHub push requested.

## Slice 39 — correction: bottom AudioBus *control*, not bottom AudioHub pane (2026-11-22)

User clarified that "move audiobus to bottom" meant moving the **interactive
AudioBus view-switch element** to the bottom of the mixer dock, **not** putting
the entire routing interface beneath the native mixer. The prior Slice 38
split-panel interpretation was incorrect. This entry supersedes that layout;
Slice 38 remains in history as evidence of the misinterpretation.

Implemented and checked in the same checkout:
- Restored the native mixer/AudioHub **exclusive two-page QStackedWidget**.
  Front is the existing original OBS AudioMixer widget, back is the existing
  AudioPatchbay. Only one occupies the dock content at a time.
- Added a *single compact*, native themed, checkable **AudioBus** QToolButton
  at the bottom edge of the dock. Clicking opens the AudioHub routing page
  and its text changes to **Audio Mixer**; clicking again restores the mixer.
  It remains usable when the dock floats or its title buttons are hidden.
  No routing graph, second header, or native toolbar is duplicated.
- Removed the old title-bar flip glyph; the title keeps the **vertical ellipsis**
  menu for native Hidden, Options, orientation and Advanced Audio Properties,
  knob mode and the channel pan/sync submenu. The native footer restoration
  fallback and the one-row horizontal pan/sync controls remain. Reverted the
  split-only tall fader/meter compression; real native sizes no longer need
  to shrink to make space for a second pane.
- Corrected README and actual cropped 8–16 KB WebP views: current native
  mixer with bottom switch, alternate AudioHub routing, and title settings
  dropdown. Removed misleading Slice 38 screenshots from the working tree;
  their original bytes remain recoverable from Git history.

Verification:
- Wrote the failing regression first (old layout still had splitter and
  no bottom AudioBus button). Focused green for dock faces/dock title icons;
  full **22/22 CTest passed**, no compiler warnings or diff whitespace errors.
  Tests check exclusive pages, bottom position, real button click, title
  accessory independence, floating and long-title fallback, restore and
  teardown.
- Real isolated OBS 32.2.0/Colorway, disposable Xvfb and config, observed
  full native mixer on first load with just the bottom AudioBus button,
  clicked bottom switch into full routing view, clicked **Audio Mixer** to
  return, then clicked vertical ellipsis to show original hidden controls
  and channel settings. Preserved native theme and source readouts in the
  screenshots. The isolated OBS instance shut down.
- Installed the exact final built binary SHA256
  `370d4baf126dfe11514843a88d660c9d745eb59e38cd8c40553f627e8d2ef961`
  through scripts/install.sh; installed file matched build byte for byte.
  Rollback backed up at
  `~/.local/share/aftermarket/rollback/obs-ui-augment.pre-toggle-only.0d63bbad9ba0.so`.
  Live user OBS PID **73590** was unchanged and not restarted; it may still
  have the previous module loaded until the user's next restart. The three
  live config file hashes (rules, action strip, front-audio) were identical
  before and after install. No user scene/audio/routing values changed.
- No push or external publication; source is local to the user's loam.

Remaining: a subsequent restart of the user's live OBS is needed to see this
installed binary in that running process; isolated tests are not evidence of
the user's active audio delivery or on-disk pan/sync source persistence.

## Slice 40 — global dock three-dot menus and Collapse/Expand first (2026-11-22)

User asked for the three-dot overflow on every OBS dock with Collapse/Expand to
start. The corrected Slice 39 bottom AudioBus switch and exclusive mixer/AudioHub
faces remain unchanged. The superseded split-panel version was considered
visually acceptable but not requested back in this slice.

Implementation:
- Extended existing DockTitleIcons to install a theme-aware more button on
  native-titled OBS and newly added plugin docks. One deferred update covers
  native Qt layout assignment after the plugin dock is created.
- The first menu item uses existing Panels canCollapse/collapsed/toggle to
  Collapse or Expand. Unsupported native/tabbed layout disables that item;
  floating, vertical and custom title bars retain native ownership and are
  not overlaid.
- The mixer keeps its richer audio-specific overflow with the same collapse
  action first, without introducing a second three-dot icon. A generic
  fallback appears if the specialized mixer icon is unavailable.
- Narrow headers elide only the visible title text to leave the menu a click
  target, preserving exact dock name in OBS Docks menu, source widget
  identity, native float/close buttons and reversible title restoration.
- README has new optimized screenshots; Panels UI explains the title menu.

Verification:
- New tests first failed for missing generic menus and action. Updated tests
  cover dock discovery, menu position, action state/trigger/restore, native
  source widget identity, floating/tabbed/custom-title fallback, long-title
  elision and single mixer overflow.
- Clean compiled module; full serial Qt CTest 22/22 pass; diff check clean.
  One earlier parallel run encountered an intermittent existing OBS routing
  teardown segfault, but the focused test and serial suite passed. It was not
  fixed or claimed resolved.
- Real isolated OBS 32.2.0 under Xvfb: Scenes, Sources, Audio Mixer,
  Scene Transitions and Controls displayed menus. Clicked Scenes Collapse,
  observed native contents hidden and Sources move up, then clicked Expand
  and observed exact native contents return. Clicked mixer title overflow;
  Collapse appeared first, followed by existing pan/sync, hidden, orientation,
  advanced-audio and per-channel options. Native AudioBus bottom switch intact.
- Installed local build with SHA256
  ea8daeb442a234924820670b63c0e14b622b58968205ce7e3103df6dd3430adb
  bytewise identical to installed module. Previous installed module backed up
  at ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-global-overflow.370d4baf126d.so.
  User OBS was not running; config hashes before and after installation matched.
  No external push, repo release or user scene/audio/routing modification.

Open: custom/floating title bars deliberately retain their own controls.
Verification was in isolated OBS, not a subsequent personal-profile session.

## Slice 41 — selectable middle ellipsis for long dock titles (2026-11-22)

User asked for an option to place an ellipsis in the middle instead of
at the end when a dock name is too long. Continues Slice 40.

Implementation:
- Every generic dock three-dot menu and the specialized Audio Mixer menu
  now include a Long titles submenu with mutually exclusive Ellipsis at end
  and Ellipsis in middle actions. Collapse/Expand remains the first action.
- Reuses Qt QFontMetrics::elidedText with ElideRight or ElideMiddle,
  preserving native full names in OBS Docks menu, click targets and teardown.
- One shared preference is stored in
  ~/.config/obs-studio/plugin_config/obs-ui-augment/dock-title-settings.ini
  via QSettings atomic sync. Default remains End when not configured.
  No source routing or existing user configuration is changed.

Verification:
- TDD red first showed missing settings-aware constructor and menu API.
  Green assertions cover both title modes, live update, checked menu actions,
  full native Docks menu name, persistence, reload, and restored titles.
- CMake build and serial 22/22 CTests passed; git diff --check clean.
- Isolated real OBS 32.2.0 / Colorway / Xvfb: open Scene Transitions
  three-dot overflow, Long titles submenu, click Ellipsis in middle,
  observe displayed Scene…itions, persist [title] ellipsis=middle to
  isolated config. Restart isolated OBS with the same config confirmed
  middle choice persisted; Audio Mixer retained its original options and
  exposed the shared Long titles submenu.
- README and optimized screenshots updated in
  docs/screenshots/readme/dock-title-ellipsis-choice.webp and
  docs/screenshots/readme/dock-title-middle.webp.
- Installed matching plugin binary SHA256
  bbeb95d87a3f90637c48edbf1dcc9f5ad33a822ef2389ea200b224dd28f718f0
  at ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so,
  previous version backed up at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-middle-ellipsis.ea8daeb442a2.so.
  User OBS PID 147889 stayed running and was not restarted. Four tracked
  user configuration paths had identical before/after hashes.

Boundary: personal OBS session must restart to load the new build, and
the user's preference remains unchanged until they select Middle.
No GitHub push, release or external publication.

## Slice 42 — app-wide middle ellipsis, beyond dock titles (2026-11-22)

User clarified middle ellipsis should apply across OBS, not only dock
headers. The previously installed dock-title preference is reused as one
shared app-wide setting, available through Long text · Entire app on all
native dock three-dot menus.

Implementation:
- New AppTextElision attaches to the Qt application from the existing
  DockTitleIcons lifecycle. Middle mode applies native textElideMode to item
  views and QTabBar; handles plain one-line non-interactive QLabels with
  reversible visible text and original-name tooltip; paints narrow
  QComboBox selection, QPushButton, QCheckBox and QRadioButton display text
  via existing native QStyle without altering actual values or action state.
- Newly created widgets/dialogs are handled. Custom Aftermarket AudioHub
  source names and submenu value captions obey the same mode.
- End remains the existing default and restores each native widget's
  former elision behavior (which may clip instead of draw a literal ending
  ellipsis), original source names and label text. Underlying OBS source
  IDs, model values, editable fields, source buttons, menu identities and
  rich/word-wrapped content are not changed. Fully custom-drawn third-party
  widgets are outside universal support; no claim of overriding them.
- The persisted preference stays in dock-title-settings.ini for backwards
  compatibility; no new user config format. Added app-text-elision-test
  and current README screenshots from the real OBS Sources list.

Verification:
- Test-first: initial missing app adapter fails, then full serial CTest
  23/23 passes; zero compiler warnings and clean whitespace check.
  Regression covers default native state, middle mode and return to end,
  model/name immutability, dynamic widgets, external label changes,
  Qt-list and tab modes, native-styled button/combo/checkbox painted pixels,
  original values and checked state, restoration and repaint lifecycle.
- Real OBS 32.2.0 with isolated Xvfb profiles loaded two synthetic sources,
  including exact full name:
  Extremely Long Microphone Input With A Distinct Ending
  In Middle mode OBS Sources list visibly paints the start and ending:
  Extremely Long M… Distinct Ending
  OBS logs confirm the complete original source name is still used. Audio
  Mixer labels, dock titles and non-interactive labels follow the mode.
  End mode preserves original native display behavior with same scene.
- Important smoke correction: old disposable profile had a stale external
  scene collection path AND an older local copied plugin binary. Corrected
  both under the ignored smoke directories, then verified loaded module
  path through /proc/PID/maps and binary hashes. A final clean binary
  was run and visually confirmed, after removing all diagnostics.
- Installed SHA256 of the clean plugin:
  d498c36337779e65038b218b0c195bbe948cb3231771d36606353eac04182700
  at ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so.
  Rollback of previously installed clean version:
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-global-text-ellipsis.bbeb95d87a3f.so
  Live OBS PID 147889 was NOT restarted. The existing user rules,
  action strip, front-audio and title setting hashes were identical pre/post.
  Only ignored disposable scene copies were renamed, not real user scenes.

Outstanding: next personal OBS restart loads the new binary. Third-party
custom drawing requires per-control adapters; editable text intentionally
is not modified. No GitHub push or publishing requested.

## Slice 43 — Aftermarket category inside native OBS Settings (2026-11-22)

User corrected the global ellipsis preference location and reminded us of the
previous plan to move Aftermarket settings into an OWN entry in the main OBS
Settings sidebar. Prior assistant research had deferred this for native
dialog lifecycle and Apply/Cancel behavior. The earlier interim attempt at
placing a global Appearance tab inside the Inspector was not committed and
was replaced with this native integration.

Implementation:
- Added ObsSettingsPage, a reversible Qt adapter for OBS 32.2.0's actual
  OBSBasicSettings QDialog. It discovers the native listWidget/settingsPages
  pair on dialog creation and inserts ONE Aftermarket sidebar item and
  corresponding native QStackedWidget page at the end (after Advanced),
  preserving all nine original category indices, layout, labels and widgets.
  Native OBS remains the owner of the dialog.
- The Aftermarket page uses normal OBS/Colorway palette and groups the
  regular UI preferences as Appearance, Menus, Mixer, Panels, Action strip.
  Includes app-wide Long text End/Middle; theme transform styling, Scenes
  and Sources stripe toggles; compact/hamburger menus, motion and submenu
  selected choices; AudioBus view, gain knobs and integrated meters, gradient
  tracks/reactive/native meters, loop and color values, source selection;
  property-group collapse; Action strip enabled and its specialized editor.
- Dock header three-dot menus now hold dock-local Collapse/Expand (plus the
  existing native mixer-specific actions). The global ellipsis selector is
  removed from ALL dock menus. Existing persisted selection in
  dock-title-settings.ini migrates without changing the file format.
- Aftermarket edits stage locally until the EXISTING OBS Settings Apply/OK
  button is clicked. Plugin-owned changes enable the otherwise disabled
  native Apply button; Cancel discards unapplied Aftermarket edits. Saves
  use existing controller/runtime setters with rollback on an operation
  failure and preserve concurrent unrelated settings. The page is removed
  on plugin emergency teardown without deleting any OBS settings page.
  The native inspector remains for specialized per-target rule editing and
  detailed color/source tools, not as the primary global settings location.

Verification:
- RED test first showed absent native settings integration. Then tested fake
  OBSBasicSettings QWidget tree with native nine-row list/stack; Aftermarket
  insertion once; categories/indices/ownership unchanged; five-tab page;
  Apply initially disabled, plugin edit enables it; Cancel discards; Apply
  persists app-wide mode and mixer/stripes/property/knobs/action-strip;
  later reopen reads saved state; native OK also saves; invalid gradients
  do not modify gradient config; adapter destruction removes only plugin
  page and restores a valid native selection.
- Full clean CMake build with no compiler warnings and serial CTest
  24/24 passed; diff check clean.
- Real isolated OBS Studio 32.2.0 / Colorway with copied sandbox-only
  plugin/config: OBS Settings opens showing ninth native categories plus
  Aftermarket as last sidebar entry. Clicking it shows native-themed
  Appearance / Menus / Mixer / Panels / Action strip content. In live XTest,
  changing the global middle setting to End enabled native Apply without
  immediately changing source names. Clicking Cancel closed Settings and
  retained middle-truncated Sources text. Reopening, choosing End, and
  clicking native Apply persisted ellipsis=end in disposable QSettings and
  visibly restored normal OBS Sources label presentation. Main OBS Settings
  buttons, native pages, and OBS scene/source identities remain.
- Updated README documents OBS Settings -> Aftermarket, native Apply/OK/
  Cancel, screenshot of its Appearance and Mixer pages, and the continuing
  specialized role of the Inspector. Earlier misleading docs pointing to
  the global option in every dock three-dot menu were corrected.
- Installed clean module SHA256
  2516150b0d904b3b00985c4b598e2e6a6d6ea2127c7b96c8cfe103b9659e17b9
  in ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so,
  matching the compiled binary byte-for-byte. Previous installed build
  preserved at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-native-settings.d498c3633777.so.
  User OBS PID 147889 was not restarted; four tracked user config files had
  identical checksums before/after installation. All configuration changes
  made in the runtime tests used an ignored disposable OBS profile.

Boundaries:
- The plugin does not replace OBS itself or its native Settings class;
  integration is guarded for the OBS 32.x Qt widget names/structure checked
  at runtime. Unrecognized future layouts are not altered.
- Specialized menu-rule authoring and extra advanced color pickers remain
  in Tools -> UI Augment Inspector until those editors are deliberately
  moved; the native sidebar contains normal global preferences now.
- Actual running user OBS must restart to load the newly installed module.
  No changes to scenes/audio routing or GitHub publication requested.

## Slice 44 — Pop out and Close moved into dock three-dot menus (2026-11-22)

Requested outcome: Every ordinary native-titled dock overflow should contain
the native window controls, so floating/close buttons do not crowd the header;
the specialized Audio Mixer overflow must remain a single menu.

Implementation:
- DockTitleIcons now hides the separate Qt title-bar Pop out and Close
  buttons only while a docked, horizontal native title has a usable
  Aftermarket three-dot overflow. This is done by temporarily masking
  QDockWidgetFloatable and QDockWidgetClosable, leaving DockWidgetMovable and
  all source/control widgets alone. This also recovers horizontal title width.
- The ordinary menu now contains Collapse/Expand, a separator, Pop out
  (native setFloating(true)) and Close (native close()). Both have native
  Qt-style icons. The specialized Audio Mixer menu uses the same shared
  menu-actions helper before its existing knobs/hidden-channel/advanced
  options, without creating a second ellipsis button.
- Each action is deferred until QMenu dispatch returns and uses QPointer
  guards to avoid a dangling QObject if a dock is destroyed mid-action.
  Before floating/closing, the dock's original Qt feature flags are restored.
  Original Qt controls are also restored for a floating, hidden, custom-
  titled, vertical-titled, or overflow-inaccessible dock, and on adapter
  destruction/emergency restore. Unrelated feature changes (e.g. vertical
  title/movable) are carried through; a real OBS Lock Docks (all flags off)
  is honored instead of re-enabling the window buttons. Dynamic plugin docks
  are discovered by the existing manager.
- Native OBS protected core docks intentionally omit DockWidgetClosable in
  OBSBasic_Docks.cpp; the Close action is disabled for them. Their normal
  Pop out remains available when OBS allows it. Explicitly restricted
  third-party dock features are also honored: this is not a new capability
  granting unrestricted closing or floating.
- README updated with two short optimized WebP captures from real OBS 32.2
  / Colorway: dock-window-actions.webp and mixer-dock-window-actions.webp.
  Previous statements claiming the separate native buttons were untouched
  were corrected.

Verification:
- TDD red before implementation: Qt dock-title regression expected native
  float/close flags suppressed and a working overflow and failed at the
  unsuppressed floatability assertion.
- Green test verifies five native docks, action labels/enablement, Collapse/
  Expand surviving, generic third-party dock creation, a real Pop out
  action on a dock followed by native floating features restored, redock
  re-suppression, custom title restoration, Qt Lock Docks disabling actions,
  explicitly restricted dock, real Close action on a closable plugin dock,
  native Qt features and exact full title/Docks-action names on teardown.
- Real isolated OBS 32.2 / Colorway runtime loaded matching new module
  from a disposable XDG profile; screenshots verified the Scenes and
  Audio Mixer menus show Pop out and Close with original controls removed
  from dock headers. XTest clicked the Scenes Pop out entry and OBS stayed
  alive; the dock detached and its native floating title handling returned.
- Full CMake build clean, serial CTest **24/24 passed**, no compiler warnings,
  git diff --check clean.
- Installed exact built .so with SHA256
  554851c6e94a41a87e521e866283f3a0588d77387cb5b8b4454d6a775208d679
  to ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so.
  Previous known-good binary preserved at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-dock-overflow.2516150b0d90.so.
  OBS was not running at install time; no user process restarted or modified.
  Four monitored user config files had identical pre/post checksums.

Boundaries: Floating OS/WM window titlebars and third-party custom title
bars retain their native controls; the plugin does not replace those title
bars. Protected OBS built-in docks remain nonclosable by design. No push
or external publication requested.

## Slice 45 — replace AudioBus activity dots with live node outlines (2026-11-22)

User clarified the AudioBus visual treatment: do not introduce another status
indicator. REMOVE the current separate activity dots entirely and use the
OUTLINE of each existing source card and output circle to show active audio.

Implementation:
- Removed the paintActivityDot renderer and both source/output dot draw calls.
  The activityForSource / outputActivity logic, including real recent measured
  signal, OBS enabled/muted state, Monitor Only handling and source aggregation,
  remains unchanged and is now the single authority for node borders.
- Measured Active source card borders and numbered/headphones output circle
  borders draw a slightly stronger line using the active QPalette Highlight.
  Silent, muted, disabled, unknown and stale signal states use a neutral outline
  rather than falsely claiming activity. Tooltip descriptions retain more
  granular signal state.
- Selected source / hovered source / connected destination remain separate:
  subtle selected-route background fills, hover-neutral emphasis and cables,
  WITHOUT granting the active accent border merely because they are selected
  or connected. Output node hit geometry, transparent corners, native source
  routing and monitor operations are not changed.
- Reclaimed former in-card dot space for a wider source label. The cable port
  and registered-source-type icons remain intact. No additional widgets,
  overlays, polling paths or settings were introduced.
- Updated the README and replaced the outdated right-side-dot screenshot with
  a 20 KB cropped WebP from a REAL OBS routing view:
  docs/screenshots/readme/audiohub-activity-outlines.webp. Old screenshot
  docs/screenshots/readme/mixer-patchbay.webp was removed from HEAD but remains
  recoverable in Git history.

Verification:
- TDD: new visual regression initially failed on sourceOutlinePixels>0 with
  the old dot renderer. Green regression requires source card and output circle
  border changes from measured input, zero changes at both old dot locations,
  source-type icon pixels untouched, and new outline recoloring when the
  live Qt Highlight palette changes. Muting a previously active source removes
  both the source's and eligible output's highlighted outlines without
  changing former dot regions. Previous signal aggregation, transparent
  circle hit testing and native drag/toggle tests remain.
- Clean build without warnings, serial full CTest **24/24 passed**,
  git diff --check passed.
- Verified in real isolated OBS Studio 32.2.0 under Xvfb: copied profile
  with actual looping tone and silence media sources. An old safe-mode.flag
  initially disabled the UI; moved it out of ONLY the disposable profile,
  never the real user's config. Confirmed the exact new module loaded from
  the disposable XDG plugin path in /proc/PID/maps and that both OBS audio
  envelope sources attached. Clicked the native AudioBus bottom switch and
  inspected graph screenshot: Tone test has active highlighted card outline,
  its eligible output circles have accent outlines, Silent test remains
  neutral, and neither card nor circle has a separate activity dot.
- Installed final compiled module SHA256
  0bc93f608aa2fe642f943f690d014169df0060ed59b4e72ef48ab124aea2dcce
  to ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so
  and confirmed installed bytes exactly match build. Prior installed build
  preserved at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-audiobus-outlines.554851c6e94a.so.
  User OBS PID 270746 was left running and was not restarted. All four
  tracked real user config file hashes were identical before and after
  installation; OBS scene/audio/routing values untouched.

Boundary: The user OBS instance must restart before it can load the newly
installed module. Activity still means measured signal in OBS, not proof of
audible physical playback. No GitHub push/release requested.

## Slice 46 — theme-aware AudioBus title-menu routing controls (2026-11-22)

User requested explicit Qt/OBS theme awareness and relocation of Show all
wires and Refresh from the AudioBus graph header into the existing three-dot
dock title menu.

Implementation:
- Removed Show all wires QCheckBox and literal Unicode refresh QToolButton
  from AudioPatchbay header, leaving the native Audio routes QLabel only.
- Added AudioPatchbay::populateRoutingMenu to append native, checkable
  Show all wires and Refresh audio routes QActions to caller-owned QMenu.
  The check is rebuilt from actual graph state each time; toggling changes
  only cable visibility, never OBS audio tracks or monitoring. Refresh calls
  the authoritative OBS route query and leaves periodic refresh intact.
  QAction callbacks guard the AudioPatchbay with QPointer for teardown.
- Added the two actions to the existing Audio Mixer dock title's only
  three-dot menu, only when its AudioBus routing page is visible.
  They are absent on the original native mixer page. Existing dock actions
  and advanced mixer controls remain intact. No second menu button, footer,
  or graph toolbar was added.
- The menu and check/hover/focus use native Qt widgets and palette. The
  Refresh icon uses the current Qt QStyle BrowserReload shape tinted to the
  current OBS QMenu Text palette role at menu creation; a system desktop icon
  initially rendered blue under dark OBS and was corrected after visual
  review. Existing graph sources, cables and active outlines are already
  Qt-palette-aware.
- Updated README and added a cropped real-OBS WebP screenshot at
  docs/screenshots/readme/audiobus-title-routing-options.webp.

Verification:
- TDD RED: test initially failed for missing menu actions and state setter.
  GREEN: checks no redundant header controls, expected QAction labels,
  object names and checkability; wire toggle and menu rebuild state; actual
  cable counts, authoritative refresh queries, unchanged OBS track and
  monitor writers, and existing monitor context-menu behavior.
- Theme RED: system icon produced identical pixmaps for different menu
  palettes. GREEN: native Qt icon tint differs with light/dark text palette,
  and light/dark QPalette changes source card/output outlines, fills and
  captions without fixed colors.
- Full CMake build without warnings, 24/24 serial CTests passed, diff
  whitespace check passed.
- Real isolated OBS 32.2.0 loaded correct sandbox .so and scene collection
  with actual tone and silent media sources. Visual check: AudioBus header
  has no Show all wires or Refresh control; both appear in mixer title menu;
  clicking Show all wires adds cable paths, menu reopens with checkmark;
  Refresh leaves routing face intact; switching to native mixer hides those
  routing-only menu actions. The icon is palette-colored, not system blue.
- Installed exact build SHA256
  a4e50200700422be1bfe26517efbca83472ebeb60fb2fa76d92a49c831cac977
  at ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so,
  verified by bytewise comparison. Previous installed module backed up at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-audiobus-title-options.0bc93f608aa2.so.
  User OBS PID 294527 remained running and was not restarted, and all four
  tracked real user settings file hashes were unchanged before and after.

Boundary: the routing actions are in the title menu on docked AudioBus.
On floating/custom-title docks the pre-existing native title accessory can
be absent; this slice did not add another title bar. No GitHub push,
external release, or change to user scenes/audio routing requested.

## Slice 47 — audio channel widths independent of source names (2026-11-22)

User asked that native Audio Mixer channels NOT grow wider merely because an
OBS source has a long name. Keep complete OBS names, existing mixer geometry,
and reversible native widget ownership.

Implementation:
- FrontAudioControls now recognizes native OBS 32.x VolControl widgets
  (also retaining older VolumeControl integrations) and locates only their
  OBSSourceLabel QLabel or older VolumeName QAbstractButton. The label gets
  QSizePolicy::Ignored horizontally, so its text/sizeHint cannot dictate
  channel width; its original vertical policy, font, text, tooltip, source
  identity, events and paint remain OBS-owned.
- A compact 68 Qt-pixel name-independent MINIMUM label allowance prevents
  OBS's centered vertical QLabel layout from collapsing names to zero width
  when size hints are ignored. Labels can use more room in wider layouts;
  no fixed width is applied to the entire channel or faders. Both vertical
  columns and horizontal rows are supported without deriving width from
  each source's name. The existing global middle-ellipsis feature may
  shorten displayed names; full source names remain in OBS.
- Only known native mixer source-name widgets are affected. Each original
  QSizePolicy and minimum width are saved using QPointer-managed entries,
  and are restored during detach/emergency cleanup (without clobbering an
  unrelated vertical policy change). New source labels are discovered on
  ordinary existing refresh/poll, including name changes.
- README now documents this explicitly with a small native OBS screenshot:
  docs/screenshots/readme/mixer-name-independent-width.webp.

Verification:
- TDD RED: actual OBS-like VolControl + OBSSourceLabel QLabel layout
  initially failed because names still had Preferred horizontal size
  policy. Initial naive Ignored policy passed sizeHint but a REAL OBS
  screenshot revealed names became invisible. Added another RED test for
  visible label width and full rollback, then introduced constant minimum
  readable label allowance; both regressions now pass. Older VolumeName
  QToolButton compatibility and native-style horizontal row tests pass.
- Real OBS Studio 32.2.0 side-by-side before/after through separate
  disposable XDG profiles. Both scene copies contained the exact long
  synthetic source name "A Very Long Microphone Name For Testing Channel
  Width Independent Of This Entire Name" and the short "Tone test" source.
  Confirmed both module versions loaded at their sandbox paths in
  /proc/PID/maps and complete long name in OBS startup logs. Before:
  native vertical mixer channel for long source noticeably wider than
  short source. Final after: similarly compact channel widths, names
  visible, long one truncated and short one readable, gain/mute/monitor and
  per-channel pan/sync controls still present. These screenshots were
  taken in isolated OBS; user scene and layout were never changed.
- Final full CMake build clean/no compiler warnings, 24/24 serial CTests
  passed, git diff --check passed.
- Installed final binary SHA256
  5eb75d76004c0d1c7b49fd233b3fc73ea85d25ba687246c82631195ad8d223e2
  at ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so;
  bytewise match verified. Previous installed binary preserved at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-name-independent-channels.a4e502007004.so.
  User OBS PID 294527 was not restarted. All four tracked real user
  configuration file hashes stayed identical before/after.

Boundary: Native OBS needs restart to load the installed library. No
GitHub push or release requested. Fully custom third-party mixer widgets
are outside this size policy adapter.

## Slice 48 — correct needless audio-source label truncation (2026-11-22)

User reported that the previous name-independent mixer sizing pass had
started shortening names even when the mixer had space. Root cause was
the fixed 68-pixel fallback assigned to *all* native OBS label widgets.
Although horizontal sizeHint was ignored correctly, this small minimum
unnecessarily collapsed the vertical source labels despite the native
VolControl's 110-pixel maximum channel width.

Implementation:
- Keep the name-independent QSizePolicy::Ignored horizontal policy, so
  source text length cannot expand the mixer channel.
- For native OBS VolControl with an explicit maximum width, use the
  existing channel width minus its layout margins as the NAME-INDEPENDENT
  readable label minimum (OBS vertical VolControl max 110). Thus the
  label can use the space OBS already allows, with no extra channel growth.
  The small fallback applies only to uncapped third-party/horizontal
  layouts, which retain expansion to available container space.
- Complete OBS source text, native tooltip/paint path, meter and gain,
  pan/sync controls, and the global user-selected ellipsis mode remain
  unchanged. The exact original label policy/minimum are still restored
  on detach and emergency recovery.
- README now clarifies when elision is justified and shows an updated,
  cropped real OBS screenshot at
  docs/screenshots/readme/mixer-name-independent-width.webp.

Verification:
- RED TDD: regression expecting native channel-capacity label width failed
  on the previous 68px implementation. GREEN test verifies both long and
  normal label have name-independent width equal to OBS's 110px cap,
  that the normal Live Latent: TTS label fits when its text measures
  within that cap, full name survives rename, and original minimum and
  sizing policy are restored. Horizontal real-style layout test requires
  substantial readable width (>=120px); prior tests still pass.
- REAL OBS 32.2.0 side-by-side with two disposable profiles using the
  same scene sources: Live Latent: TTS and A Very Long Microphone Name
  For Testing Channel Width Independent Of This Entire Name. Verified
  each OBS process loaded the specific old/new module from its sandbox
  XDG path and full source names in OBS logs. Old screenshot shows
  Live…TTS needlessly shortened; corrected screenshot shows the full
  Live Latent: TTS, with the very long source still appropriately
  truncated. Both channels stay equal-width; gain, monitor, pan/sync,
  and meter controls remain present. No actual user's scenes modified.
- Clean full CMake build, 24/24 serial CTests passed, no compiler
  warnings, git diff --check clean.
- Installed SHA256:
  b668f0bea95d5444f756d29602cc81198e474fa9c84bf5e25b152900e518d580
  at ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so,
  verified bytewise. Previous binary backed up at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-name-label-width-fix.5eb75d76004c.so.
  User OBS PID 294527 remains running and was not restarted; the
  four monitored real user config files had unchanged hashes.

Boundary: a real OBS restart is required to load the installed plugin.
No GitHub push/release or audio scene/routing change requested.

## Slice 49 — restore native Qt text ownership (2026-11-22)

Reason: User reported app-wide nonsensical middle-ellipsis of ordinary labels,
including Filters and Select color, after a sequence of narrower mixer-width
fixes. This reflected architectural drift from Aftermarket's Tampermonkey-
for-OBS purpose into global replacement of native QWidget paint paths.

Current root-cause evidence:
- The installed module's AppTextElision intercepted all QEvent::Paint
  events for QPushButton/QCheckBox/QRadioButton/QComboBox, built incomplete
  QStyle options, subtracted extra pixels from already style-managed content
  rects and substituted shortened strings. Separately, it rewrote QLabel
  text to an elided copy, which also changed QLabel sizeHint and could cause
  Qt layouts to shrink around the abbreviation. Native buttons must retain
  Qt/Colorway painting and layout authority.
- Two isolated real OBS 32.2.0 copies with the *same* scene, window geometry,
  theme and stored middle-ellipsis preference showed independent failures
  in the installed module: Select color appeared as Sele...olor and a third-
  party Free upgrade to Stream Suite button became needlessly abbreviated.
  The corrected module shows both complete. Scene and source names in OBS
  logs and data remained unchanged. Side-by-side evidence is in
  docs/screenshots/readme/native-control-paint-comparison.webp.

Implemented:
- Removed app-wide custom painting of standard Qt pushbuttons, checkboxes,
  radio buttons and combo boxes. Their QStyle/style-sheet rendering,
  native geometry, focus/disabled/checked semantics, original text and
  QSS stay owned by OBS/Colorway and respective plugins.
- Eliminated all QLabel::setText-based elision. Normal QLabel widgets are
  untouched. A deliberately narrow known OBSSourceLabel display adapter
  paints only a *visually overflowing* source name in the selected middle
  mode and exposes the original name as a tooltip. Original QLabel::text,
  sizeHint, source IDs and rename notifications stay intact; tooltip is
  restored only when it was injected by this adapter.
- Retained native QAbstractItemView::textElideMode and QTabBar::elideMode,
  with prior preferences restored when switching off or unloading. The
  stored user preference remains in the existing Aftermarket Settings
  Appearance page and requires no migration. Aftermarket-owned dock title,
  AudioBus, and menu-choice text continues using its own existing bounded
  font-metric calculations.
- Eliminated global whole-widget-tree scans on every resize/layout request
  and child-add event. Newly shown/polished native item views and tabs pick
  up the current mode locally, with a single full scan on explicit mode
  transition. Removed dead public text helper methods.
- README corrected: the preference applies where supported by native Qt
  elide APIs or a specific Aftermarket adapter, not an unconditional right
  to repaint every native or third-party widget. This is a deliberate
  compatibility boundary rather than an attempt to silently emulate Qt.

Verification:
- Focused Qt regression covers native style-sheet Filters button retaining
  both native paint and full text; native buttons, checkboxes and combo boxes
  paint unchanged with the global middle preference; ordinary QLabel text
  and sizeHint unaffected; OBS source-name QLabel elides only in paint, never
  rewrites source text or layout; dynamic source rename, child item views and
  tab bars; settings transition and teardown restore full native behavior.
- Full CMake build clean, serial CTest **24/24 passed**, no compiler warnings,
  and whitespace check clean.
- Final exact module SHA256:
  dd67f6ce0eb65e512472adf317fe0c3dd475cd438a1d01227f94a8d1558b6c58.
  Verified in isolated real OBS with matching sandbox module from proc maps;
  same source names load fully, selected native Color source displays
  "Select color" in full, while third-party "Free upgrade to Stream Suite"
  also remains full. No OBS log errors attributed to Aftermarket.
- Installed byte-exact module at
  ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so.
  Saved prior installed module at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-native-text-restoration.b668f0bea95d.so.
  User OBS PID 294527 left running; tracked user config files
  rules.json, action-strip.json, front-audio-controls.json, and
  dock-title-settings.ini had identical hashes before/after install.

Boundaries and remaining architecture audit:
- This slice closes a verified shared rendering regression, not a blanket
  certification of all Aftermarket features. Other architecture-sensitive
  interceptors (gradient paint hooks, dock-title feature changes, mixer
  label sizing, panel layout changes, and menu QSS) remain candidates for
  targeted review against real OBS behavior; no unverified broad refactor.
- Qt/third-party custom-painted widgets do not automatically support
  forced middle ellipsis. The default native behavior is intentional;
  future adapters require concrete user value and real runtime tests.
- User OBS needs restart to load installed library. No GitHub push or release
  requested. No scene/audio data was touched.

## Slice 50 — independent selected AudioBus outline; all wires on by default (2026-11-23)

User requested two focused changes to the existing AudioBus canvas:
1. Selected audio source nodes must retain a distinct outline, not just a
   filled background, even when their measured audio is not active.
2. Show all wires must be enabled when the routing view first opens.

Implementation:
- The selected source uses the current Qt QPalette::Link color for its
  outer border, with a palette-derived fallback if it matches the signal
  Highlight or node background. The existing measured Active signal keeps
  the Qt QPalette::Highlight color. A selected+active node has both:
  selection outer perimeter, live signal inner line. Unselected active
  sources retain their signal-color perimeter, and inactive unselected
  nodes remain subdued. No dots or hardcoded colors were introduced.
  The selected route's subtle fill, source icon, ports and cables remain.
- Canvas::showAll defaults true; each new AudioBus view immediately draws
  all connected source/target wires, and the native dock menu Show all
  wires QAction opens checked. The option remains reversible at runtime.
  Hovering a destination no longer filters unrelated wires while all-wires
  is enabled; focused-only hover behavior remains in the off mode.
  No change to OBS routing, monitoring, or source names/settings.

Verification:
- TDD red: initial default-check assertion failed with pre-change code;
  green test covers default all-wire cable count (10 for fixture), native
  checked menu state, hover keeping all 10 cables, selection changes
  retaining all wires, toggling to focused-only (7 cables), and full
  rebuild of a fresh QAction reflecting the current graph state.
- Focused Qt image tests verify selection outer pixels change on selection,
  unselected nodes stay subdued, Link palette color changes selected
  border only, live audio adds an inner activity stroke without losing
  selected border, and prior mute/live/theme/output signal tests still pass.
- Actual OBS Studio 32.2.0 isolated Xvfb profile using two media sources
  (Tone test and Silent test), with exact compiled module loaded at its
  sandbox path. Screenshots show selected Silent test node outlined and
  wires from both sources visible at startup, while the Audio Mixer dock
  title menu opens with Show all wires checked. README routing screenshots
  updated to this new behavior.
- Full build with no warnings, serial CTest **24/24 passed**,
  git diff --check clean.
- Installed byte-exact module SHA256
  ea5984764cc9fb8d6ca27fd1095d5e02df76fff9e9628542929a699e02ba0857
  at ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so.
  Backed up previous binary to
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-selected-outline-all-wires.dd67f6ce0eb6.so.
  Real user OBS PID 405867 was not restarted; four tracked user settings
  files were byte-identical before and after installation.

Boundary: existing live OBS needs restarting for the installed module to
load. No remote push, release, source routing or audio data mutation.

## Slice 51 — one clearly distinct outline color for selection vs audio activity (2026-11-23)

Correction: the preceding AudioBus slice drew both an outer selected border
and an inner active ring on selected+active sources, and the Colorway theme
resolved Link and Highlight to visually similar shades of blue. The user
wanted only two clearly different outline colors, not layered decorations.

Implementation:
- Each source still has exactly ONE outline. Selected wins and uses
  QPalette::Link (blue in current OBS theme). Unselected sources with a
  measured active signal use an activity color; outputs with live routed
  audio use that same color. Inactive unselected sources/outputs stay neutral.
- A small palette-aware helper keeps the normal QPalette::Highlight color
  when its hue is already sufficiently distinct from Link. When Link and
  Highlight resolve to nearly the same hue, derive a contrasting active
  hue from Link by rotating the hue; retain theme-derived brightness/alpha.
  In Colorway this is blue for selection and green for audio activity.
- Removed the separate inner active ring on selected+active sources.
  The selected border remains stable regardless of measured signal. Did
  not alter cable visibility, target routes, status readings, or Show all
  wires default (still on). No separate dots or new UI elements.

Verification:
- TDD RED: updated test rejects the inner stroke, requires stable selected
  source pixels after its signal becomes active, verifies mute does not
  alter selected border, verifies unselected activity changes its outline,
  and requires a minimum hue separation of 65 degrees, not just a change
  of luminance between two blues. GREEN after one-outline change and hue
  contrast fallback. Existing Qt palette and routing tests still pass.
- Real isolated OBS 32.2.0 with Tone test and Silent test, compiled module
  confirmed loaded at the sandbox path. Selected Silent test outline RGB
  (68,100,199) is blue; active Tone test outline RGB (68,158,39)
  is green; active Track 1 circle uses green. Screenshot refreshed at
  docs/screenshots/readme/audiohub-activity-outlines.webp.
- Full build clean (no warnings), 24/24 serial CTests pass,
  git diff --check clean. Byte-identical module installed with SHA256
  84271c6c7191d06def6b29ce5750f0b458a9b2b9ab258992acb794b6c909d92a
  at ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so.
  Old installed .so backed up to
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-single-colored-outlines.ea5984764cc9.so.
  User OBS was not running at install. Four tracked user config files
  unchanged. No GitHub push or unrelated changes.

## Slice 52 — native dock and AudioBus UI animations (2026-11-23)

Goal: Animate Aftermarket's existing UI collapse/expand and view transitions
without replacing OBS native widgets, repurposing OBS scene transitions,
adding global paint hacks, or changing saved scenes/audio routing.

Implementation:
- Reused the existing global motion preference in rules.json, exposed at
  OBS Settings → Aftermarket → Menus and Tools → UI Augment Inspector. Wired
  it as a live callback into Panels and DockFaces, so Motion off retains the
  immediate behavior and Motion on applies to future UI interactions.
- Panels: 165-ms InOutCubic height animation for the existing native
  QDockWidget collapse/expand path. The original content and dock remain
  OBS-owned. To prevent QMainWindow from snapping directly to the endpoint
  when content is hidden, pin both minimumHeight and maximumHeight to the
  intermediate animated height and request native resizeDocks each frame.
  Track and restore original min/max heights and width on normal expand,
  interrupted expansion, dock closure, emergency restore and plugin cleanup.
  Existing restrictions for floating/tabbed docks remain. Use Qt animation
  style hint SH_Widget_Animate and the global Motion preference.
- DockFaces: 155-ms OutCubic crossfade between real Audio Mixer and
  AudioBus pages, using a temporary click-through, nonfocusable QLabel
  screenshot of the outgoing page over the newly selected true widget.
  Neither OBS mixer nor routing widgets receive an opacity effect or are
  cloned/replaced. Overlay self-deletes at finish and is cleared on rapid
  reversal or detach. Motion off skips overlay and switches immediately.
- Updated the native global Motion checkbox caption, Inspector tooltip and
  status messages; README now distinguishes UI animations from actual
  OBS streaming/video scene-transition effects and includes a genuine OBS
  3-frame collapse + 3-frame AudioBus crossfade image at
  docs/screenshots/readme/ui-motion-docks-and-audiobus.webp.

Verification:
- TDD RED: focused tests initially failed on constructors missing Motion
  callback; introduced implementation, then found a further RED on actual
  dock geometry (animated maximumHeight while Qt still snapped on hide).
  Fixed by pinning min/max to animated height, confirmed native intermediate
  geometry in Qt test and real OBS screenshots. A RED emergency-restore test
  caught pending expand bounds remaining constrained; repaired with saved
  original constraints and cleanup. Regression now exercises reverse
  mid-motion, reduced Motion mode, exact restored bounds, and native dock
  deletion while a collapse animation is in flight.
- DockFaces focused regression verifies an overlay and QPropertyAnimation
  only when Motion is enabled, unchanged real OBS QWidget effects and
  identities, click-through behavior, rapid reversal cancellation, cleanup
  after 250 ms, and direct switching with Motion off.
- Real isolated OBS Studio 32.2.0 in Xvfb with sandbox-only Motion enabled,
  exact module loaded at the sandbox profile plugin path, actual media
  sources and routing page. Captured fade-start/mid/end showing native
  mixer giving way to AudioBus; captured pinned-0/20/50/90 frame series
  showing Scenes native dock gradually shrinking and neighboring docks
  naturally repositioning rather than snapping. No relevant OBS log errors.
  Screenshot montage uses these captured frames, not simulated UI.
- Full CMake build with no compiler warnings; 24/24 serial CTests passed,
  git diff --check clean. Compiled SHA256
  8b4d920fb2d0da3ed431afee433b4a34cf3a865d810fa31bafe6a783352dc136.
- Installed binary byte-for-byte to
  ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so,
  with rollback of prior installed module at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-ui-motion.84271c6c7191.so.
  User OBS was not running during installation; all four monitored user
  config file hashes stayed identical before/after.

Boundary: no animations of actual OBS scene transitions, stream actions,
or arbitrary third-party widgets; this slice covers native-supported dock
collapse/expand and the current two-page Audio Mixer/AudioBus switch.
No GitHub push or release requested. Motion is already on in user's saved
rules.json, so these UI transitions become visible next OBS launch.

## Slice 53 — compact popup placement follows its opening point (2026-11-23)

User showed an actual OBS Filters Add effect menu with compact columns
opening at the wrong position relative to its trigger. Root cause in the
Qt 6.4.2-specific MenuLayout::present: it resized a menu from the native
narrow/tall dimensions to wide/multi-column dimensions but reused the old
horizontal position, clamping only to the screen edge. A concrete test at
1920x1080 reproduced the bug: a 58-entry menu opened at x=1499 rendered
with its right edge at x=1916, 417 px away from its trigger.

Implementation:
- Capture the opening mouse position during QMenu::aboutToShow (before Qt
  assigns the initial native geometry), then validate its horizontal
  proximity to the original Qt popup geometry on first presentation.
  Never assume an unrelated cursor position from a programmatic popup.
- Reflow large root menus using that stable opening point in BOTH axes.
  Prefer opening right/down when there is space, otherwise flip left/up;
  clamp to the available geometry of the screen containing the opening
  point. Do not recalculate the anchor from later mouse hover events.
- Parent QMenu/QMenuBar submenu popups retain their native Qt positioning.
  Unrelated small menus and Qt versions without the exact private-layout
  ABI continue to use the existing paths. No action text, model data,
  QAction ownership, hover target or item rectangle was changed.
- README compact-menu section now explains opening-point anchoring.

Verification:
- TDD RED on real XCB 1920x1080: for an Add-filter-like popup of 58
  actions, opening at (1499,879) produced a 954x319 menu at (962,560),
  with right edge at 1916 rather than 1499. GREEN after change: the same
  menu is at (546,561), right edge 1499, while every action is present
  and actionAt(actionGeometry.center()) identifies the original QAction.
- Rechecked other corners and bottom placements at XCB 1920x1080, XCB
  3840x2160 and Qt offscreen. In 4K, opening at (3419,1959) now gives
  a four-column menu at (2466,1641) with the right edge at 3419. A
  delayed-reflow test checks a cursor move between opening and presentation.
- Actual OBS 32.2.0 Filters dialog and Add effect list tested via separate
  Xvfb/XDG profile and exact new module loaded from its sandbox path.
  The available Color-source effect popup (two columns in this profile)
  still opens directly at the Add button (222,799); its actions remain
  intact. The full 58-item long menu behavior is covered by actual Qt/XCB
  integration, not claimed as a matching real OBS source-specific list.
- Full CMake build clean with no compiler warnings; 24/24 serial CTests
  pass, and git diff --check clean. Installed new binary SHA256
  9801994460ee4acfd07fa8dcb4cd37379d4cae62a11976981abd236a0aaec7f3
  at ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so.
  Previous installed module preserved at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-menu-placement.8b4d920fb2d0.so.
  The user's running OBS PID 24070 and four tracked real user plugin
  configuration files were unchanged by the install.

Boundary: User's OBS must restart to load the new plugin. No external push
or release requested in this turn. The isolated test OBS and Xvfb may be
closed after verification without affecting the user's real OBS process.

## Slice 54 — alternating Scenes/Sources row background strength (2026-11-23)

Requested: adjustable visual strength for the existing alternating
background stripes in the native OBS Scenes and Sources list widgets.

Implementation:
- Added one shared 0–200% Strength slider to OBS Settings → Aftermarket →
  Appearance and the detailed Tools → UI Augment Inspector → Panels →
  Alternating list backgrounds. Live percent readout in both places.
- 100% preserves previous chosen/theme normal and alternate row colors
  exactly, including existing saved configurations without the strength key.
  0% blends alternating into normal background; 200% doubles the native or
  authored RGB difference (channels clamped 0–255). Any intermediate
  strength uses the linear mix. Both lists share the same setting.
- Reuses RowStripes native QPalette Base/AlternateBase approach. Colorway
  SceneTree QSS alternate painting uses a narrowly scoped idle-row override
  when strength differs from default, preserving native selected/hover
  states, source-specific rows, scene grid layout, widget identities and
  other third-party list views. Existing override cleanup on disable
  remains unchanged.
- Persisted in the already-supported listRows JSON object as integer
  strength, strictly validated 0–200 (no strings, fractions or out-of-range
  values). No migration required and no change to old settings unless the
  slider is moved.
- Inspector previews through RowStripes.configure while dragging, saving
  only on slider release/keyboard value change. Native OBS Settings uses
  existing Apply/OK/Cancel staging and undo semantics.
- README documents slider semantics and both entry points; added native
  isolated OBS settings screenshot at
  docs/screenshots/readme/alternating-row-strength.webp.

Verification:
- TDD RED: row-stripes contrast checks at 0/50/200, actual SceneTree
  painted pixels, native-theme QSS without custom colors, Controller
  rejection of invalid values, native settings slider Apply/Cancel and
  Inspector persistence all failed prior to implementation. GREEN after
  changes. Inspector regression additionally proves dragging previews
  RowStripes without saving, then final valueChange persists.
- Actual OBS Studio 32.2.0 sandbox with isolated XDG profile and real
  installed-in-sandbox compiled module shows Aftermarket Appearance
  Strength slider at 180%, dark theme preserved. Changing to 0% in OBS
  Settings did not mutate its sandbox rules.json before Apply; Apply
  saved 0%. Moving to 200% and pressing Cancel kept saved 0%.
  Never modified the user's current real rules.json during this test.
- Full CMake build clean, 24/24 serial CTests pass without warnings,
  git diff --check clean.
- Installed byte-identical module SHA256
  968b659c716fecda921a51fcbf3df763f9765dbc3edcbddbe4b51ffcdb682129
  at ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so.
  Previous binary saved at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-row-stripe-strength.9801994460ee.so.
  User OBS PID 24070 remained running; all four tracked real user
  plugin settings files were hash-identical before/after install.
- No push requested. User needs an OBS restart to load the new module.

## Slice 55 — readable Action Strip dock show/hide labels (2026-11-23)

User wanted the text for dock show/hide buttons cleaned up. Current real
action-strip.json holds one button with empty label and target controlsDock,
which ActionStrip previously rendered literally as the technical object ID.

Implementation:
- For dock toggles without an explicit custom label, resolve the native
  QDockWidget via its saved stable objectName, then render its full
  toggleViewAction text. Thus controlsDock displays "Controls", not the
  internal ID. The Docks menu action remains the authority even when
  Aftermarket abbreviates/pads the visible dock header for limited space.
  Explicit user-authored labels remain authoritative; missing dock IDs
  remain diagnosable, and the button remains disabled.
- A checkable dock button has a stable plain title regardless of state,
  with dynamic tooltip and accessible name "Hide Controls" when visible
  and "Show Controls" when hidden. The checkmark/pressed state still shows
  visibility; no extra on-button wording or width churn was added.
- Overflow menu entries for dock toggles are also checkable, show the
  same full native name and track enabled/checked state and tooltip. The
  Action Strip editor's dock list and native dock chooser now display
  full names instead of the technical objectName where possible (ID
  remains available in the chooser to disambiguate same-name docks).
  Original docking, content, action targets, hotkeys and saved configuration
  are unchanged.

Verification:
- TDD red with actual user-equivalent empty dock label: initial test failed
  because mixerDock rendered as a raw ID. Green checks native "Audio Mixer"
  label, checked state and Show/Hide tooltips/accessibility, native action
  title remaining full when window title is shortened, dock rename updating
  the text, custom labels overriding, and persistence of blank original
  labels. Narrow bar regression exercises checked/unchecked overflow
  actions including the actual dock visibility toggle and restored state.
- Real OBS 32.2.0 isolated Xvfb profile with a copy of the user's existing
  single controlsDock Action Strip item (no real user config mutations)
  and the exact compiled module loaded from sandbox plugin path. Top-right
  button visibly reads "Controls"; clicked once to hide actual Controls
  panel while button remains, clicked again to restore it. Screenshots
  in build/dock-text-smoke/controls-toggle.png,
  controls-hidden.png and controls-restored.png. No relevant OBS log errors.
- Full CMake build clean; all 24/24 CTests pass, no compiler warnings,
  git diff --check clean. Byte-matched installed module SHA256
  bac4894eec30e32c1eb25898af6b5eb2f27fa2a1f9e6ad691b4d7e8bfb6291cb
  at ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so.
  Previous binary backed up to
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-dock-toggle-labels.968b659c716f.so.
  User OBS PID 99268 was not restarted; rules.json, action-strip.json,
  front-audio-controls.json and dock-title-settings.ini hashes are identical
  before and after installation. No GitHub push requested.

Boundary: the actual user's running OBS must restart before displaying the
updated label. No native dock action data or streaming settings are altered.

## Slice 56 — two-sided dock backside flip (2026-11-23)

Requested exploration: whether a card-flip animation between the front and
back sides of an OBS dock would be feasible or excessive. Chosen a restrained
210 ms half-turn in the existing DockFaces two-page Audio Mixer/AudioBus path,
replacing (not layering over) the older 155 ms crossfade.

Implementation:
- Retained existing global Motion toggle, Qt animation style hint, bottom
  AudioBus/Audio Mixer button and actual QStackedWidget page identities.
  Motion disabled still switches immediately with no temporary widget.
- New internal FlipFrame paints two QPixmap snapshots, captured once from
  the outgoing and newly selected real native pages. A 210 ms InOutSine
  QVariantAnimation drives a horizontal pseudo-perspective half-turn:
  outgoing face folds to the center; incoming face unfolds. The temporary
  overlay has no focus or mouse input, uses the current Qt palette for its
  background and is deleted on completion, interruption, or dock detach.
  The actual OBS mixer, AudioBus widgets, routing, and streams are never
  rotated, duplicated, replaced, or assigned a graphics effect.
- README Motion explanation and existing real-OBS screenshot montage updated
  from crossfade to actual captured flip frames. No new preferences or
  unrelated UI changes.

Verification:
- TDD red against prior crossfade: required temporary QWidget named
  aftermarket-view-flip, bounded 175–260 ms QVariantAnimation, real pixel
  changes after an intermediate frame, QStackedWidget identity preserved,
  quick reversal clearing the earlier frame, no native QWidget effects,
  and no overlay when Motion is disabled. Green with flip implementation.
- Real isolated OBS 32.2.0 used native Audio Mixer and actual AudioBus
  audio-route page in the same dock, with the expected module loaded from
  the sandbox plugin path. Before, mid-turn and settled screenshots showed
  visible intermediate geometry; the correct final routing page was active,
  with no relevant OBS errors. Repeated using an isolated build exact binary
  SHA256 aa0ada16bdf7eb89d7ed01cc8b6208e5ecf97e3a2c8f0c3981b7b517acdd2e9e,
  with both frame change and destination-page change verified.
- Concurrent unrelated dock-layout work appeared uncommitted in the shared
  checkout while verifying. Preserved that work entirely and built the flip
  separately from the checked-in HEAD plus only the modified source/test
  files, in an ephemeral temporary directory outside Loam. Clean 90-target
  CMake build without warnings. Original 24 tests each pass under appropriate
  display backend: 23/24 in one XCB suite, and menu-bar-compact passes offscreen;
  panels and obs-routing pass under XCB but fail under unavailable/flaky
  offscreen conditions. Thus no single 24/24 CTest invocation is claimed.
- Existing user's running OBS session and actual plugin configuration were
  not used for development; separate Xvfb/XDG config profiles only.

Boundaries: only docks already managed by DockFaces get the flip (currently
the Audio Mixer/AudioBus backside). No new global widget interception or
animation engine, no forced motion, no remote push requested. Other in-flight
dock-layout files are outside this change.

## Named dock-layout macros — 2026-11-23

- Native Qt DockLayouts implementation with versioned, integrity-checked JSON, stable snapshot IDs, required native dock IDs, QSaveFile persistence, explicit saves only, one-level Undo and missing-dock refusal.
- Tools menu entry and dialog for Save, Switch, Undo, Rename, Update and Delete. Action Strip now has a layout action type, enabled by stable identity, disabled if its saved layout disappears.
- Tests: TDD red/green for absent dock-layout header and for missing Action Strip integration. Qt tests exercise real QMainWindow saves and restores, case-insensitive duplicate names, corrupt file handling, missing docks and Undo. 26/26 full CTest passed. Isolated OBS 32.2 loaded the new plugin and registered the new Tools layout action with marker AFTERMARKET_LAYOUT_TOOLS_20261123.
- Preexisting/concurrent changes to README.md, dock-faces.cpp, dock-faces-test.cpp, and dock animation screenshot are not part of this change. Stage only focused layout feature files. No live OBS config touched, no push.

### Real OBS layout GUI regression (2026-11-23)

- Isolated OBS 32.2.0 Xvfb instance with temporary HOME and temporary native
  probe plugin loaded exact build/obs-ui-augment.so. Tools action found and
  enabled. Native Aftermarket manager opened; Save current created OBS Layout
  E2E; mixerDock was moved to a different QMainWindow dock area; Switch to
  layout restored the original area; Undo returned mixerDock to the moved area.
- Probe log at /tmp/aftermarket-layout-obs-e2e-20261123/obs.log:
  AFTERMARKET_REAL_GUI_TOOLS_ACTION=PASS,
  AFTERMARKET_REAL_GUI_SAVED_NAME=OBS Layout E2E,
  AFTERMARKET_REAL_GUI_SAVE_SWITCH_UNDO=PASS.
  OBS exited 0. No real user OBS config, dock state or profile touched.

### Local installation — 2026-11-23

- Explicit user accepted implementation of JR Dockie-style layout switching
  inside Aftermarket; native module installed to
  ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so
  using existing atomic scripts/install.sh. Verified installed bytes equal
  the passing build: SHA-256
  a30c230b005f9c417cff21f169d5240e05b46e69a881a09ce3d5351f32e9a448.
- Previous installed binary backed up (and compared) at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-dock-layouts.aa0ada16bdf7eb89.so.
- An existing OBS process (PID 166750) remained running throughout the
  atomic module replacement. The new module activates only on the next
  voluntary OBS restart; no user session, scene, profile, rules, dock layout,
  stream, or source state was changed. Normal OBS GUI after restart still
  requires user confirmation. Do not claim it was hot-reloaded.
- Last verification: post-commit build and 26/26 CTests PASS; disposable
  OBS 32.2 end-to-end GUI test saved, switched, undid native mixerDock
  layouts and exited 0. No remote push.

## Slice 58 — embed OBS 32.2 native Add Source picker beside Sources (2026-11-23)

User supplied an image of the new OBS 32.2 native Add Source chooser and
described its 1040x620 standalone window as a UX regression, preferring to
incorporate it into OBS without replacing OBS's source-creation workflow.

Implementation:
- SourcePicker is a tightly scoped QApplication event adapter for only the
  native dialog named OBSBasicSourceSelect with required sourceTypeList,
  existingScrollArea, sourceVisible and addExistingButton children. It acts
  on Qt's pre-show Polish event, BEFORE the dialog enters its exec loop.
  Reparenting after Show was experimentally proven to terminate QDialog::exec
  prematurely, so that unsafe path is deliberately avoided.
- Instead of any new source implementation, reparent the existing QDialog
  as a bounded child QWidget of the main OBS window, beside the native
  sourcesDock. A responsive ~700–820 wide and 460–540 tall overlay preserves
  source-type list, preview cards, recent items, native signals, create/add
  logic and subsequent Properties dialog. Reduces native type-list minimum
  from 460 to 240 and keeps it scrollable; long type labels expose their
  exact full text via tooltips. Preserves OBS palette/theme.
- Adds a compact Add Source title and accessible close button because the
  original desktop titlebar no longer exists. Uses the existing native
  dialog result and modality. When Sources dock is hidden, the main window
  is too small, or the expected native controls are missing, leave OBS's
  original standalone source dialog unchanged.
- Native OBS Settings → Aftermarket → Appearance now exposes "Embed Add
  Source picker in OBS", enabled by default. Apply/OK persists explicitly
  in plugin_config/obs-ui-augment/source-picker.ini; Cancel discards staged
  changes. Opt-out restores the standalone OBS picker on its next opening.
  No changes to OBS scene, sources, or configuration files by this setting.
  Emergency recovery disables the hook without forcibly closing any
  active source dialog.
- README added behavior explanation and real isolated OBS screenshot
  docs/screenshots/readme/embedded-source-picker.webp.

Verification:
- TDD RED: missing SourcePicker module; GREEN unit tests for native dialog
  identity and required control contract, child-widget embedding, bounded
  geometry, in-window source dock anchoring, modal exec accept, accessible
  close title, scroll height and full-name tooltips, disabled fallback,
  incomplete dialog fallback, and QSettings persistence/reversibility.
  Native Aftermarket settings test checks staged Apply/Cancel checkbox state
  and commit via the existing OBS Settings integration.
- Actual OBS Studio 32.2.0 under disposable Xvfb and isolated XDG profile
  with byte-matched test plugin: clicking the true Sources dock plus opened
  the ORIGINAL source selector in the OBS main window with a new compact
  Add Source header; selecting Image and pressing Add a new Image created
  a real native Image source and opened its ordinary OBS Properties dialog.
  Clicking the added close icon dismissed the picker; clicking Sources plus
  reopened it. No relevant OBS log errors. User OBS was never touched.
- Clean isolated source tree was built from checked-in HEAD 0b85cda plus
  only these source-picker changes, to avoid unrelated concurrent QuickFind
  edits in the shared working tree. Complete CMake build with no compiler
  warnings and serial CTest **27/27 passed**.
- Shared checkout contains in-progress unrelated QuickFind work (CMake,
  plugin, Action Strip, new files). Transplanted the source-picker changes
  surgically and staged only their hunks for plugin.cpp/CMakeLists.txt,
  preserving QuickFind work in the unstaged working tree. No push requested.

Boundary: the source-creation Properties editor remains OBS's existing
dialog; this slice embeds the initial Add Source picker only. No OBS fork,
no reimplementation of scene/undo/source creation, no global dialog changes.


## Nutty-inspired Quick Find — 2026-11-23

- User asked for the next Nutty video improvement after successful JR Dockie
  layout macros. Built a lightweight native Aftermarket Quick Find palette
  rather than a permanent QAU-style search dock: source/scene/filter names,
  type names, common path/URL settings, parent-scene context and ranked
  multi-token searches. Native actions open Properties or the owning source's
  Filters; explicit Go to scene uses preview scene in Studio Mode.
- Native Tools menu entry, Action Strip search item and configurable OBS
  frontend hotkey with scene-collection save/load callback; no default
  shortcut, no new global keyboard interception.
- Runtime lookup by source/filter UUID; stale sources and removed filters
  fail closed. Catalog is built on palette activation and explicit Refresh,
  not continuously on the render thread. 5,000-entry and recursion caps.
- TDD: quick-find-test, quick-find-obs-test and quick-find-strip-test were
  created RED, then passed with real libobs sources and Qt widgets. A
  stale-filter regression failed before the ownership check and then passed.
- Initial disposable OBS harness GUI checks passed but process crashed at
  exit due to the temporary fixture retaining source refs. Fixed fixture
  cleanup and reran in fresh isolated profile: real OBS 32.2.0 GUI Tools
  launch, native source search, URL, filter and parent-scene search, scene
  navigation, native registered hotkey callback and cleanup all passed;
  OBS exited 0. Verified log:
  /tmp/aftermarket-quick-find-hotkey-isolated-20261123/obs.log.
- No changes to user's real OBS scene collection, no new dock, no push.

### Local installation verified — 2026-11-23

- User's Linux Mint Aftermarket user plugin updated via atomic scripts/install.sh;
  installed path ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so.
  Installed SHA-256 matches the exact source build exercised by an isolated
  real OBS 32.2 GUI test, including Tools Find Sources, source/URL/filter/scene
  lookup, scene jump, keyboard hotkey routed callback, fixture cleanup and
  normal process exit:
  9343fc50d5e3e8e51a256a356ba831cef1df3843c6217a4347ec7f802e1f4437.
- Preserved previous installed module at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-quick-find.1409118e24fc47b1.so.
  Verified byte-for-byte backup and destination match. OBS was not running
  during the swap. No scene collection, layout, rules, streaming settings or
  saved hotkey bindings changed.
- Original post-feature regression suite passed 30/30. A later post-commit
  rerun exposed an intermittent preexisting Panels test (assertion at
  tests/panels-test.cpp:78, dock height after only 65 ms): three identical
  direct reruns passed twice and failed once. Search-focused tests and real
  OBS GUI passed. No unrelated dock animation changes made in this task.
- src/plugin.cpp carries a separate, unrelated in-progress SourcePicker
  comment difference after the feature commit; left it unstaged intentionally.
  No push performed.

## Cue Deck interoperability direction — 2026-11-23 (design decision; not implemented)

User specifically wants Aftermarket Cue Deck to orchestrate existing OBS plugins while
we develop first-party versions; existing-plugin users must not be forced to migrate
to use cues. Do not embed copies of third-party plugins or make their installation
mandatory. Design cue steps as semantic capabilities (switch layout, animate source,
start named macro, change scene, activate effect), resolving to independent adapters
with feature/capability discovery and user-pinned provider selection where multiple
providers exist. Support stable native OBS frontend hotkeys and documented obs-websocket
vendor requests before considering plugin-specific internal hooks. This machine has
move-transition, advanced-scene-switcher, emulens, hyperShaderFX installed. Exeldro
Move supports OBS filter/hotkey triggering; Advanced Scene Switcher documents
AdvancedSceneSwitcherRunMacro websocket vendor request. JR Dockie can be a
supported optional external-provider target where actually present, not a Linux
dependency. Our native Aftermarket dock-layout backend is already implemented.

Guardrails: missing/unsupported providers must be visible as unavailable rather
than silently substituting an action with different semantics; on-air and
irreversible actions must be explicit; do not modify third-party configuration;
do not confuse an action being dispatched with the action completing. Keep
provider-specific fields isolated, user cue definitions provider-independent,
and native implementations incremental rather than a forced replacement.
No cue engine or adapter implementation is claimed here. Next focused slice:
one vertical capability across native OBS and one verified external plugin,
with runtime discovery and a full real-OBS test; only then generalize.

### Cue Deck direction refinement — 2026-11-23 (supersedes adapter-first priority)

User clarified that well-designed OBS plugins already expose hotkeys and does NOT
want separate third-party adapters unless they make Aftermarket materially
better. Build Cue Deck atop the existing NativeActionBridge stable hotkey
enumeration/triggering, native dock-layout switching, and documented OBS
frontend actions first. Avoid an Exeldro-specific adapter as the first slice.
Add narrow provider-specific integration only when hotkeys cannot express
parameters, query state, signal completion/error, or guarantee intended
on/off semantics. A toggle hotkey alone cannot serve as a deterministic
"enable" or "disable" operation without confirmed state. Preserve plugin
independence, no forced migration, no reimplementation for compatibility's
sake. Next viable engineering slice is a small sequencer of existing OBS
actions/layouts/hotkeys with explicit safety and error semantics. This is
a design correction, NOT implemented code.

## Compact Add Source split — 2026-11-23

User reported the embedded stock picker was cropped and requested a substantially smaller interface, independent Add existing filtering, and single-click creation from source types. Replaced the oversized native thumbnail layout in the embedded presentation with a 380x400 bounded panel, compact native source-type rows (click/Enter creates via OBS's original create button), and a separate existing-source list with native type selection and case-insensitive name search. Existing rows delegate selection to the actual OBS card buttons; the native Add existing button retains the real source identity and addition logic. Recent uses OBS's limited recent list; the type selector exposes all existing sources of the selected type. Shared native visibility checkbox. Native fallback and persisted opt-out retained. No new source creation implementation, or scene/undo data changes.

Verification: focused RED test reproduced missing split, old oversized/fallback geometry and missing direct creation; GREEN verifies 680x440 main window, bounded panel, new/existing separation, hidden native cards, type and name filtering, correct native callback identity, disabled/incomplete fallback, and preference persistence. Real isolated OBS 32.2.0 Xvfb :253 loaded exact module, showed both compact modes (380x400 as a child window), filtered 'col' to Color, enabled native 'Add 1 existing', added Color to Scene, then one click on Image created Image 2 and opened native Properties. Logs and screenshots in build/compact-picker-v2-smoke. Full build succeeded without warnings; CTest 29/30, known offscreen panels geometry assertion line 78 failed, same panels test passed under XCB on :253. All 30 tests therefore passed across compatible environments, not one combined CTest run. README screenshot replaced with real compact views. Preserve unrelated plugin.cpp comment edit. No push.

## Compact menu monitor anchoring — 2026-11-23

Reported long compact context menus appearing on another monitor. Actual desktop: HDMI-0 3840x2160+0+0, primary DP-2 1920x1080+905+2160. Isolated dummy Xorg :255 reproduced these exact monitor rectangles without touching user desktop. Regression before fix: root popup requested at (1005,2260) on lower monitor, pointer at (1005,1079) on upper, compact geometry moved to (1005,1079) 522x298 because old anchor validation compared x only. Resolve monitor once from native global popup geometry or native causedPopup triggering action rectangle; reject cross-monitor pointer anchor, don't trust lagging QWindow::screen. Submenus position against parent row using final column size; menu-bar popups similarly anchor to action. Clamp to one monitor's available geometry; existing column sizing/hit testing and single-column source context behavior preserved. Multi-head regression verifies both screens, stale cross-monitor cursor, actual Qt keyboard submenu, parent side placement, every action rect/hit target. RED reproduced exact jump; GREEN both heads. Full build clean; 29/30 offscreen CTest, preexisting panels geometry failure passed single-head Xvfb :256 XCB (dual-head panels test has separate frame intersection assumption, not addressed). Real OBS 32.2.0 isolated dual-head :255, exact module loaded: Filters Color right-click Add submenu on upper (466x238 at 443,450), moved dialog to lower monitor (1050,2210), reopened actual context Add submenu (466x238 at 1293,2583); both entirely on triggering monitor, aligned beside parent, screenshots in build/menu-dual-monitor-smoke. No relevant log errors. Preserve unrelated plugin.cpp comment edit. No push.

## README organization and fresh captures — 2026-11-23

Reorganized the original 957-line README into a 201-line visual product overview by feature family, with detailed instructions and configuration examples preserved in docs/user-guide.md (linked table of contents). Added Dock Layouts and Quick Find discoverability, consistent AudioBus naming, corrected old collapse-motion, audio-activity, menu-monitor and action-strip descriptions. New real OBS 32.2.0 captures from isolated Xvfb :257 with the same installed Aftermarket binary: Quick Find filtered source/filter, actual saved dock layout, split Add Source picker with name filter, measured activity in AudioBus. Added aligned nested Filters Add capture from preceding exact dual-monitor runtime check. Five focused optimized WebP assets total ~69 KiB; visually reviewed. Relative file links, image decode, heading anchors, balanced code fences, git diff --check verified. No production code or user settings changed; unrelated plugin.cpp change excluded. No push.

### Cue Deck provider choice clarified — 2026-11-23 (supersedes hotkeys-only reading)

User explicitly corrected the overcorrection: existing good OBS plugins, especially
Exeldro's Move, should be USED directly and deeply when they offer a good solution.
Hotkey registration is a useful generic integration channel, not a ceiling or
a reason to exclude richer integrations. Build Cue Deck around the best
existing capability: use native OBS hotkey for simple triggering, OBS source
and filter API where appropriate for discovery/parameters/state, and supported
plugin/vendor workflows when they offer materially better orchestration.
Keep Exeldro Move as a first-class eligible provider, not merely a disposable
compatibility shim or something we must rewrite. Build Aftermarket-native
capabilities alongside excellent existing solutions only where our implementation
adds distinct value; no forced migration, no automatic replacement of effects.
Preserve user-selected provider and semantics of cues, discover capabilities
before claiming support, and don't confuse triggered with completed.
This is a DESIGN DECISION only; no Cue Deck runtime or Move adapter implemented.


## Cue Deck — first working native slice (2026-11-23)

- Scoped implementation: named ordered cues of Aftermarket native dock-layout
  snapshots, stable OBS/native/plugin hotkey identities, and explicit waits.
  No forced replacement of Exeldro Move or other existing OBS plugins.
  Tools menu manager supports new/edit/delete/run/stop, add/reorder/remove
  layout/hotkey/wait steps, and readable action grouping. Native Action Strip
  cue button follows stable cue ID, updates caption on rename, disables when
  cue deleted; overflow preserves availability.
- Versioned atomic separate cue-deck.json config. Caps 32 cues, 48 steps,
  30 seconds per wait and 120 seconds cumulative wait. Invalid/corrupt loads
  do not replace current parsed cues. All actions preflight against live
  layout and hotkey choices before any dispatch. Runtime failure halts the
  remaining sequence; cancel stops pending timers without claiming undo.
  No cue runs automatically at OBS startup. Dispatch status deliberately
  distinguishes action invocation from effect completion.
- Qt RED/GREEN regression: new cue-deck-test and cue-strip-test cover
  persistence, malformed config recovery, name uniqueness, invalid step
  types/durations, missing dependencies/preflight no partial execution,
  ordered actions, wait, single flight, cancel, dispatch failure, manager
  widget availability, stable action-strip target and disabled stale button.
  Existing action-strip and dock-layout tests stayed green. Full build and
  32/32 CTests passed.
- Isolated real OBS 32.2 GUI test (no user scene collection): opened Tools
  Cue Deck, authored a cue in actual nested dialogs, picked a registered
  test-plugin frontend hotkey, persisted cue-deck.json, clicked Run and
  verified routed hotkey callback and exact dispatch-only status; exited OBS
  with code 0. Log /tmp/aftermarket-cue-obs-gui3-20261123/obs.log.
- Exeldro Move 3.2.1 was loaded in a separate isolated real OBS GUI session;
  created and attached an actual move_source_filter to a disposable source.
  In one run its source-scoped Start/Hold hotkeys registered; in others
  they were not present until source properties/ticks. This slice therefore
  supports Move by its *actually registered* native hotkeys and does NOT
  claim automatic Move-filter discovery or direct start/finish integration.
  Source test sessions exited 0. Specific Move completion has not been
  measured. Deeper Move integration should be implemented only once stable
  trigger semantics are verified against this installed version.
- Local installation verified using the exact final OBS-GUI-tested module
  (SHA-256 15fe75f65b77c2986e38acca2379b27203f2686777f7fdc61016a7a4c70c8c8a).
  Final isolated OBS GUI also loaded Exeldro Move 3.2.1 alongside the actual
  module and passed all authoring/save/hotkey-dispatch/status checks, exited 0:
  /tmp/aftermarket-cue-final-obs-gui-20261123/obs.log.
  Previous installed module backed up and byte-verified at
  ~/.local/share/aftermarket/rollback/obs-ui-augment.pre-cue-deck.9ca21fdae63d6ed7.so.
  scripts/install.sh installed byte-identical binary at
  ~/.config/obs-studio/plugins/obs-ui-augment/bin/64bit/obs-ui-augment.so.
  Active OBS process PID 285986 was left running; feature activates after
  normal OBS restart. All existing plugin config file SHA-256s verified
  unchanged before/after installation. Postcommit focused 6/6 tests passed.
  Unrelated plugin.cpp comment change preserved unstaged. No push.

## Linux OBS32 CI and README consolidation (2026-11-24)

- Reuse the source-pinned SDK approach from Framerot, strict native testing
  and install-layout verification from Timeline, and product-first README
  conventions established across the OBS plugin portfolio. The initial
  Aftermarket and Streaming Media pilots share identical self-contained
  verification helpers; do not introduce a remote shared-workflow dependency
  until the hosted jobs qualify.
- Downloaded and SHA-256-verified OBS 32.2.0, built its SDK locally in an
  isolated directory, and clean-built committed source 3f9aa35 plus the
  scoped CI changes. All 32 native CTest cases passed; no skips.
  Staged package contained only the expected native module; no embedded
  RPATH/RUNPATH or unresolved shared libraries, and both libobs libraries
  resolved to the freshly built SDK. Checksum and extracted bytes verified.
  Archive SHA-256: a2b6fc5f5d6b197bfc8cca25d9dc22e178cb80596d1b886e23e3fe4e10e42509.
  Evidence: /tmp/obs-ci-pilots.Kk7s56/obs-ui-augment-ci.log.
- README relative link regression, shell syntax and YAML structure passed.
  Hosted GitHub Actions runs are not yet established; no push, release,
  source export, production installation, or OBS restart. Streaming Media's
  CI deliberately excludes bundled yt-dlp/Deno and live network playback;
  release licensing and wider platform qualification remain separate gates.

## Source picker native surface layering — 2026-11-24

During the gallery refresh, the embedded Add Source child was visibly occluded by native preview/transform surfaces. Root fix: keep the original OBS QDialog as a frameless window-modal transient owned by the main window instead of reparenting it as an ordinary child. Position in global coordinates within the owner's client area and relevant monitor; maintain dock-relative compact bounds, no always-on-top flag. Preserve native creation/add-existing/Properties, opt-out and dismissal. Stop placement timer on completion; reject if owner/dock disappears or owner minimizes. Transform visual refresh now yields to active modal dialogs in addition to popup/inactive window guards.

RED: source-picker regression with native preview widget failed child/window/transient-parent assertions on prior implementation. GREEN: offscreen and XCB focused tests pass, including native surface pixel check, modal ownership and bounds. Full build clean; 32/32 CTests pass. Actual OBS 32.2.0 isolated Xvfb :259, Rosé Pine, main moved to (120,70), exact built module loaded: selected Color with visible custom transform overlay, picker at (392,361) 380x400 fully painted above preview; transform overlay not visible during modal picker. Filtered existing Color and added it through native Add 1 existing, then single-click Image created Image 3 and native Properties. Transform overlay returned after clicking back into OBS (Xvfb without window manager does not automatically restore owner focus). Screenshots/logs in build/picker-layer-smoke.euQyAN; picker README asset recaptured from these verified views. No broad UI refactor, user settings changes or push. Earlier gallery refresh remains separate; unrelated plugin.cpp comment excluded from commit.

## Aftermarket internal identity migration — 2026-11-24

Renamed module/build/staged package to aftermarket.so, OBS module display name to Aftermarket, runtime logging and legacy Inspector/Panels/widget identifiers to Aftermarket names, docs and CI package validation updated. Existing checkout remains obs-ui-augment to avoid breaking workspace references. Existing stable hotkey and dock-layout IDs preserved. Gradient exclusions remain limited to the renamed original four owned widget IDs, not all aftermarket-* descendants (native mixer controls still receive gradients).

Linux installer stages the new binary and retires the entire old plugin package into an external rollback directory before publishing the replacement. It restores the old package if publishing fails. Configuration is not migrated while the existing OBS instance is running: the new module moves the complete legacy config directory at startup, before constructing persistent services, including unknown files and safe-mode.flag. Existing populated destinations, invalid paths and symlinks fail closed rather than overwrite configuration. Manual side-by-side user installation is rejected; system-wide old modules must also be removed. Docs include upgrade and rollback instructions.

RED installer test failed because old installer expected obs-ui-augment.so; new config migration test initially failed to compile without its implementation. GREEN full native build and 34/34 CTests passed. Isolated OBS 32.2.0 Xvfb :260 upgraded a copy of the previous installation using scripts/install.sh, loaded aftermarket.so from the new plugin directory, logged [aftermarket] and registered layout/Quick Find/Cue Deck tools. Complete previous config files matched SHA256 checks after migration (rules, strip, layouts, picker, front audio and unknown receipt); native mixer backside and gradient widgets visible with renamed IDs. Local CMake install payload is exactly aftermarket/bin/64bit/aftermarket.so; no RPATH/RUNPATH or unresolved ldd dependencies. CMake strips build RPATH, so staged binary is not byte-identical to build binary. README link validator passed. Build emitted existing Qt AUTOMOC diagnostic for knob-test; no claim of hosted CI execution or other platforms. Local runtime receipts: build/identity-smoke.C7HuoE. No checkout rename, no unrelated changes or push.

## Compact Add Existing thumbnails — 2026-11-24

User requested thumbnails in Add Existing without expanding the compact picker. ExistingRows mirrors each native OBS SourceSelectButton's thumbnail QLabel pixmap into a 64x36 aspect-preserving decoration, 44px row height, retaining the 380x400 frameless transient and separate unchanged Add New type list. Uses QPixmap cache keys to avoid repeated scaling; asynchronous native updates are mirrored on the existing refresh timer, only for name-filter-matching rows. No independent source rendering or changes to native selection, source UUIDs, filtering, or creation. Thumbnail availability and cadence remain governed by OBS's manager, including native type-icon placeholders for non-video/unconfigured sources or pending previews; offscreen native thumbnail scheduling is not overridden.

RED source-picker test failed for missing icon and size/late-update behavior. GREEN tests verify native pixmap pixels, asynchronous change without replacing card, portrait aspect preservation with transparent padding, null pixmap handling, filtering and native add identity. Full 34/34 CTests pass. Exact aftermarket.so loaded in isolated OBS 32.2.0 Xvfb :261 (build/picker-thumbs-smoke.Kl6pg7): verified native Color thumbnail, Add 1 existing action, and configured Image 3 with a disposable geometric test image through native Properties. Its actual image appeared in both Recent Sources and Image-filtered list, with native icons for empty images/audio. README gallery updated from those runtime shots. No claim of overriding native thumbnail scheduling for arbitrarily long or scrolled lists. No push; preserve unrelated plugin.cpp comment edit.


## Native mixer manual ordering — 2026-11-24

Added opt-in drag ordering from native source name widgets in the existing mixer title overflow. Lock defaults to on at startup; saved UUID order persists independently of OBS source settings, unknown rows and non-channel layout slots stay untouched, hidden IDs retain their saved slots, and reset/detach restores observed native layout. No upstream code copied (reference repository has no explicit license). No new dock or custom audio engine.

RED: existing front-audio-controls test failed on missing unlock action; GREEN: drag, lock, rebuild, persistence and detach passed. Native OBS 32.2.0 isolated Xvfb profile with synthetic Tone/Silent sources: actual module loaded, native name mouse events changed original channel coordinates from (285,692)/(395,692) to (395,692)/(285,692), order persisted, native orientation switch rebuilt vertically with Silent above Tone; native shutdown reported two unattributed leaks. Evidence: /tmp/aftermarket-order-native-20261124/obs-geometry.log. Actual mouse events were sent by a temporary Qt probe, not a physical pointer. No live installation/restart. Per-scene ordering, pinned channels and AudioBus order synchronization remain future work.

Final suite: 34/34 passed on confirmation run. One prior run had an unrelated timing-sensitive panels animation assertion at line 78; isolated rerun passed. Focused mixer test also covers side-by-side drag, stretch and reset.

## Shared native mixer and AudioBus channel order — 2026-11-24

AudioBus now reads the same UUID order as the native mixer, sorts only its presentation, keeps additional routes in their original order, refreshes synchronously on face show (before flip snapshot), and preserves selection and routing identity. Reset restores default routing order. Cable previews use their original source UUID even if presentation order changes. No additional ordering file or routing writes.

RED: cross-face regression could not compile against missing order-provider API. GREEN: front-audio-controls and audio-patchbay tests passed; expanded test exercises hidden face changes, UUID selection, additional routes, reset and no routing writes. Isolated OBS 32.2.0 actual plugin loaded, native channel drag then immediate AudioBus flip showed Tone test first on both faces; reset restored Silent test first on both. Native probe log /tmp/aftermarket-order-sync-native-20261124/obs.log; built and staged module SHA256 74a41d5c734fdff64b7efad3e55685c4f5a6a30497516684fc11c3f6a892e614. OBS shutdown reported two unattributed leaks, as in preceding slice. Full CTest runs 33/34, only pre-existing timing-sensitive panels assertion line 78 failed; isolated panels rerun passed. No production install/restart or push. Pinned channels and optional per-scene ordering remain unimplemented.


## Optional Audio Monitor device sends — 2026-11-24

User requested installation of Exeldro Audio Monitor and integration into AudioBus. Installed upstream official Linux x86_64 0.10.1 package payload under ~/.config/obs-studio/plugins/audio-monitor; ldd found all runtime libraries, package SHA256 0cd326b90f5b0fafc812b5c406edf802118f12ccf5e3dd309a3966fe190cc886. Actual regular OBS startup log 2026-11-24 21-11-50.txt confirms version loaded. No system-package change or real-device routing changed by testing.

AudioBus optional backend discovers native device IDs, draws named destination nodes and real filter-derived wires, creates only explicit requested audio_monitor filters (50% gain, inactive-source mute, independent of source mute/fader), removes only owned sends, preserves external filters, rejects identifiable same-device capture loops. Right-click wire or destination opens per-send gain, pan and delay controls; intersections allow route choice. Stores real filter settings in OBS scene collection; no new DSP/audio engine or copied upstream code. Native tracks/monitor remain unchanged. Missing plugin leaves native graph usable; physical-output signal is not measured in graph. Existing linked/source-mute-linked filter settings are not edited; independent mute/linked-mode controls and device visibility selection remain open. Offline/unlisted sends are managed in native Filters.

RED focused test initially failed missing device adapter/parameter interfaces. GREEN tests exercise optional absence, external ownership, native filter settings, idempotence, track isolation and visible wire count; headless test drains libobs destroy queue before shutdown. Actual isolated OBS 32.2.0 with official module, temporary PipeWire null sink and synthetic Tone source: drag created exactly one real filter, native tracks/monitor unchanged; recorded monitor stream RMS 1339 at initial gain, wire context editor changed filter gain 50 to 25 and captured RMS dropped to 71; click removed filter, native settings unchanged. Actual pan/delay settings tested through libobs bridge, not acoustic delay/stereo measurement. Probe logs /tmp/aftermarket-device-native-20261124/obs2.log and obs-gain.log; capture-gain.raw; temporary sink unloaded. OBS again reported 2 unattributed shutdown leaks. Running regular OBS session left intact; integrated Aftermarket binary is built but not installed while OBS runs. No push.

Final confirmation: full 34/34 CTest cases passed; headless OBS routing test passed 30 consecutive repetitions after explicit destroy-queue barrier (normal obs_wait_for_destroy_queue returns false without video/audio initialized). Earlier final attempt hit pre-existing panels animation flake and a headless libobs teardown race; no production crash observed.


## Device visibility and independent mute — 2026-11-24

Added persistent per-device visibility in the existing routing title menu, atomic JSON saved by device ID, independent of OBS filters. Unchecking never changes routing or audio; renamed devices retain visibility. Connected but muted/disabled sends retain dashed wires, duplicate drag is idempotent. Independent mute uses actual Audio Monitor filter gain zero and stores the desired gain separately on its settings, not filter enable (upstream automatically re-enables on scene activation). Gain edits while muted preserve silence; unmute restores chosen gain. External and linked filters remain protected. Actual independent device metering and linked-volume modes remain open.

RED: focused tests failed before visibility/mute APIs existed. GREEN: Qt regression verified saved visibility across widget recreation/rename and no filter deletion; libobs regression verified actual gain zero, re-enable while muted, gain edit and restoration, invalid values. Isolated OBS 32.2.0 + Audio Monitor 0.10.1 real virtual PipeWire sink: wire editor mute retained filter, filter volume 0, gain edit while muted left 0, reopened editor retained mute, unmuted to 25%, disconnected unchanged native track/monitor. Captured RMS 1339.3 before mute, 0.0 during, 71.2 after unmute. Evidence /tmp/aftermarket-device-options-native-20261124/obs.log and capture-mute.raw. No physical speaker playback; virtual sink removed. Full 34/34 CTest passed. Regular OBS running, no production binary replacement or restart; no push.


## Wide Studio Mode bottom transition strip — 2026-11-24

User annotated the README Studio Mode comparison to remove the central vertical transition column from wide layout, reuse the compact horizontal strip below the two wide views, and reclaim the central display area. Keep original OBS controls, original QVBoxLayout class, quick transition signal identity, scrollbar/chevrons and original fixed-preview restoration. Wide places the same QScrollArea wrapper in the central vertical layout directly below canvasEditor and above source context controls; narrow places it back in the original canvas slot. Wide displays have equal stretch; native Preview includes extra built-in margins/zoom controls, so its outer widget can be slightly wider. Existing focus modes retained. Studio exit/re-entry cleans up wrapper without deleting native controls. Original option position/alignment/stretch restored. Deferred arrow callbacks now use QPointer.

RED focused regression at horizontal wide strip; GREEN verifies layout positions, equal stretch in synthetic host, wide focus, narrow reflow, native object identity, exit/re-entry and restoration. Fixed recurrent test-only dock-animation timing flake by explicitly advancing animation clock and comparing current pre-animation height (not earlier two-dock geometry). Full 34/34 CTest passed. Actual isolated OBS 32.2.0 Xvfb probe: wide native Preview 541x492, Program 525x492; horizontal strip 1070x66 directly below both; narrow 568px strip remains between stacked displays; wide→narrow→wide and Studio off/on passed. Native screenshot visually inspected and README wide screenshot replaced. Initial probe's strict 4px outer-widget width assertion was too narrow for real OBS Preview's built-in extra margins; final tolerance 24px, no native size policy overrides. Runtime receipts /tmp/aftermarket-studio-bottom-20261124/obs-confirm.log and studio-wide.png. No regular OBS restart/install or push.

## Named workspace checkpoints — 2026-11-24

Added Workspace checkpoints inside existing Dock Layouts manager. Independent immutable UUID bundles capture freshly saved native scene JSON, dock state/required IDs, UTC timestamp, and allowlisted Aftermarket settings (missing files explicit). Native save is deferred; wait for frontend save callback, read only when collection identity remains unchanged and file mtime advances. Accept native collection filename with or without .json suffix. SHA256 of canonical payload, bounded reads, 32 bundles, owner-only file permissions, atomic writes, invalid data left intact. Restore docks only is confirmed and rolls back on Qt failure. Export scene and staged recovery folder with selected settings, scene, layout preset and recovery instructions, refusing overwrite. No full live restore, collection switching, media/profile/plugin binaries or third-party backup mutation; Scene Collection Manager remains independent. Recovery exports may contain private source settings, kept local.

RED new test failed missing API, then exportRecovery missing. GREEN persistence, exact scene bytes, allowlist, missing settings, duplicate/corrupt rejection, no-overwrite exports, layout-only restore and settings preservation. Full 35/35 CTests passed on final build. Actual isolated OBS 32.2.0 native Tools action and checkpoint manager exercised with disposable scene renamed; initial runtime revealed SceneCollectionFile already included .json, fixed and reran. Final native probe shows list count 2, 11 docks in each checkpoint, mode 0600 and scene bytes matching actual native scene file. Runtime logs /tmp/aftermarket-checkpoint-native-20261124/obs-final.log; test profile only. No live restoration, install or push. Remaining: controlled complete workspace restore, collection-linked layouts, Scene Collection Manager backup action shortcut.


## Scene Collection Manager companion integration — 2026-11-24

Optional integration via native frontend hotkey identities, no plugin code copied. Dock Layouts opens real Scene Collection Manager via scene_collection_manager after closing modal; Workspace checkpoints adds opt-in (unchecked) companion backup via backup_scene_collection only after durable local checkpoint exists. Requires loaded module and unique registered hotkey. Respects manager's configured backup root and retention; conservative ASCII filename/OBS identity match avoids manager's sanitized-name collision behavior. Skips known near-current timestamp collision. Verifier compares newly created file's parsed scene object excluding only upstream backup name; a no-op or mismatched file never claims success. Failure leaves independent checkpoint intact. No third-party restore hotkeys automated, no automatic setting or collection overwrite. Companion receipt currently shown at capture, not persisted as a link; no browsing or automatic full workspace restore yet.

RED missing verification API; GREEN regression matching new backup, no-op and mismatched file. Real isolated OBS 32.2.0 and actual installed Scene Collection Manager 0.1.2 module: checked companion option and created checkpoint; UI reported verified native backup 20261124_220027.json, file independently exists in disposable Untitled backup folder; shortcut opened actual Scene Collection Manager dialog. Evidence /tmp/aftermarket-scm-native-20261124/obs.log. No production collection/backup changed. Full suite evidence /tmp/am-scm-full-test.log. No installation or push.


## Source Dock integration — 2026-11-24

Installed official Source Dock 0.5.1 Linux x86_64 release payload to ~/.config/obs-studio/plugins/source-dock (package SHA256 6b1d7109180aea5663ce1904d5d8feaa07909e0e0b4df2ad0536dd900f273381; ldd no missing libraries). Aftermarket recognizes actual SourceDock content via Qt metaobject, assigns Sources glyph independent of user title, adds Configure source docks to existing overflow only when a unique localized native Tools action exists; dispatch queued with QPointer. No upstream code copied, no private methods called, no replacement preview engine. Ordinary layout and Action Strip discovery use native dock ID; Action Strip selection not exercised end to end in this slice. RED classify overload missing; GREEN title-icon tests. Isolated OBS 32.2.0 loaded actual installed module, recreated seeded disposable Color source dock, actual title icon/overflow present, shortcut opened native Source Docks dialog, created checkpoint containing native dock ID and modules.source-dock.docks with source, preview, properties, filters, placement, zoom and scroll settings. Evidence /tmp/aftermarket-source-dock-native-20261124/obs.log and isolated checkpoint. Existing OBS shutdown callback warnings seen in probe; no production collection modified. Direct pinning, refresh modes and full checkpoint restoration remain open. Source Dock installed, Aftermarket build not installed or pushed.


## Direct Source Dock pinning — 2026-11-24

Quick Find optional Pin to workspace action for sources and scenes, never filters. Resolves actual libobs UUID at activation, checks native Source Dock manager action, opens a fresh native settings dialog, validates known 0.5.1 Add grid structure and localized action, exact source combo name/data, unused title, chooses capability-appropriate settings, invokes native Add button and verifies created actual SourceDock widget before claiming success. Uses existing plugin creation/render/persistence path, not a private symbol or a second preview engine. No scene switch or replacement of existing docks. New unique names use source name + pinned suffix; existing title collisions get numbered names. Unsupported form fails closed; user can still use manager. No direct source-list context menu or reduced-refresh mode yet.

RED Quick Find PinSource API absent. GREEN search action selection, filter rejection, hidden unavailable action, form rejection for missing source/wrong label/already edited form, validated capability toggles. Full 35/35 CTest passed. Actual isolated OBS 32.2.0 with Source Dock 0.5.1: Quick Find selected Color; real Color · pinned dock created, class SourceDock, native scene unchanged, Aftermarket header present; saved scene JSON contains original Pinned test source and new Color · pinned bound to Color with preview and filters enabled (upstream omitted properties for this source). Probe logs /tmp/aftermarket-source-pin-native-20261124/obs.log; process required bounded timeout on shutdown, so graceful teardown not verified. Production collection untouched; no installation of Aftermarket or push.


## Optional Frame Interleave integration — 2026-11-24

Installed official 0.2.0 OBS 32 Ubuntu 24.04 x86_64 release to ~/.config/obs-studio/plugins/obs-frame-interleave-filter; package SHA256 158d08619ed7081f8cd1ddbffb3fc7466a582c0c19835e87b4252015cbff83d3, dependencies resolved. Quick Find right-click menu exposes Off-air frame limit only for async video inputs when actual registered filter type net.nagater.obs-frame-interleave-filter.filter exists. Explicit interval 0–1000 ms, 0 removes managed filter, no automatic enable. Stable source UUID, settings ownership marker, duplicate/external filter protection, native save. Upstream handles obs_source_active bypass; no claim of per-dock throttling, measured FPS or GPU savings. Source-wide behavior documented.

RED new backend and UI APIs absent; GREEN real libobs test fixture creates/updates/removes only marked filter, rejects missing backend, invalid range/stale source/external filter; Quick Find dispatch eligibility tested. Final 36/36 CTest passed. Actual isolated OBS 32.2.0 loaded official plugin 0.2.0; synthetic async source, native Quick Find right-click action, dialog set 100 then 500 then 0; actual native filter type/settings/count verified 1/1/0. Runtime /tmp/aftermarket-interleave-native-20261124/obs.log. Frame cadence and GPU reduction not measured. No production scenes changed; Aftermarket not installed/pushed.

User explicitly permits forking shared projects when beneficial. Prefer a maintained, license-compliant fork with real extension points when upstream lacks needed APIs (Source Dock native pin API and independent preview scheduling are promising); not a blanket requirement to fork every dependency. Preserve attribution/license, upstream provenance and separate maintenance boundaries. No fork created in this slice.


## Source Dock workspace API fork — 2026-11-24

Local fork at ~/loam/obs-source-dock, branch workspace-api, upstream Exeldro
0.5.1 (4b80c3e1f503ede990842ef9019879fc1da48901); fork commit 4c55683.
GPL-2.0 license and module identity/persistence retained; no GitHub publication.
Versioned source_dock_pin_v1 C ABI accepts UUID and dock title on UI thread,
rejects stale/duplicate/off-thread calls, uses actual Source Dock widget and
source-capability defaults. Aftermarket prefers exported API, falls back to
existing guarded form only if symbol absent, never falls back after API
rejection. Native source dock creation uses the existing persistence mechanism.

RED exported-symbol test on baseline; GREEN build and symbol check. Actual
isolated OBS 32.2.0 verified direct creation, invalid UUID, duplicate title and
worker-thread rejection; Quick Find pinned Color with no manager form, unchanged
active scene and correct native dock class; saved module data confirmed both
new docks. Initial normal shutdown crashed (exit 139); gdb located
SourceDock::DisableShowActive -> QSplitter::replaceWidget ->
QWidgetPrivate::reparentFocusWidgets during destruction. Fork now skips
reparenting/layout changes during destruction while disconnecting signals and
releasing preview callbacks/showing reference. Same native probe with final
build exited 0; two unattributed OBS memory leaks reported. Logs under
/tmp/source-dock-workspace-api-native-20261124 (gdb.log, obs-teardown.log).
Fork retains native integration smoke source and symbol test. Aftermarket full
36/36 CTest passed. No production install or push; independent preview rates,
frozen thumbnails and further lifecycle testing remain open.


## Independent Source Dock preview refresh — 2026-11-24

Fork ~/loam/obs-source-dock workspace-api commit f0147cd. Qt read/write
previewRefreshFps property (0 live, -1 freeze, 1–60 FPS) and
previewRefreshAvailable. Scene JSON preview_refresh_fps defaults to live.
For SDR displays, bounded 2048px-long-edge RGBA viewport texture is rendered
on a per-dock deadline and presented every display callback. Freeze stops
source renders after initial capture; source or cache dimensions invalidate.
Non-SDR bypasses cache; no source or Program throttle, no claim of total GPU
savings; presentation remains at OBS cadence, cache up to 16 MiB per dock.
Existing preview checkbox provides controls-only. Aftermarket existing
three-dot overflow discovers writable property, exposes rate submenu and
requests native scene save on accepted changes. Stock plugin lacks submenu.

RED cadence missing, then deadline regression with late sample 105ms
followed by 200ms; GREEN anchored deadlines, skipped elapsed slots and
freeze/backward clock tests. Real isolated OBS 32.2.0 native menu exercised
on synthetic source, with independent synthetic Program source. Final
2-second samples: live dock/program 59/59, 10fps 20/60, freeze 0/60.
Sampled screen RGB 178,51,26 identical in all modes. Existing dock restored
5fps; frozen preference -1 saved; normal exit 0, two unattributed leaks.
Evidence /tmp/source-dock-refresh-native-20261124/obs-final.log; native
probe source committed in fork. Aftermarket 36/36 CTest passed. No
production install or publication; HDR cache and broader visual/content
testing remain open.


## Lightweight Source Dock lifecycle and cached resolution — 2026-11-24

Fork ~/loam/obs-source-dock workspace-api commit 0a37ed0. Separate
persistent previewRequested from actual visibility; balanced showing
reference via PreviewVisibility, detach render callback before display
destruction, release cached RGBA texture when inactive; hide/show and
controls-only resume without duplicate callbacks. Native display destruction
on hide releases swapchain; tested Linux X11 only. Qt previewVisible and
previewSupported properties expose Controls only in existing Aftermarket
overflow; previewResolution property (320–2048, default 2048) caps cached
SDR viewport dimensions with aspect preserved/no upscale. Cache bytes
property measures nominal RGBA payload, not total VRAM. Preferences saved
as native scene settings; no source filter or Program mutation. Freeze
recaptures on reopening/cache resolution change. Visible previews still
present at OBS cadence. Shared texture cache deferred: independent zoom,
crop, background, cadence and freeze semantics need a stronger sharing key.

RED missing visibility and resolution helpers; GREEN standalone visibility
state transitions and aspect/bounds tests, cadence and ABI tests remain green.
Final actual isolated OBS 32.2.0 probe (Linux Xvfb) native dock menu 10 FPS,
320px cached resolution, hide/reopen, controls-only/re-enable. Full cache
1,295,712 bytes, lowres 211,200 bytes, hidden/controls zero bytes and render
calls over two seconds while independent Program source rendered 60 times.
Showing flag false when hidden/controls, true again on resume. RGB solid
sample unchanged in visible modes. Native scene saved resolution 320,
preview true; normal OBS exit 0, two unattributed leaks. Collapse uses
widget hide path; specific Aftermarket collapse menu not independently
exercised. Logs /tmp/source-dock-lightweight-native-20261124/obs.log.
Aftermarket 36/36 tests passed. No installation or push; Windows/macOS,
HDR and complex-source visual fidelity/performance remain unverified.


## Responsive source/filter property columns — 2026-11-24

New PropertyColumns presentation adapter for native PropertiesContainer
QFormLayouts under OBSPropertiesView in OBSBasicProperties/OBSBasicFilters.
Auto default, width-driven one/two/three columns (340 logical px per column),
explicit max modes 1/2/3. Scoped, coalesced show/resize scan; reflow contiguous
compact rows in original row-major order in nested grids; preserve actual
labels/widgets/sublayouts, callbacks, hidden rows and wide/complex controls.
Recognizes native numeric slider/spinbox pairs, checkbox/combo, native hex
swatch/button color picker; adjacent compact group boxes can share a row,
group interiors remain native. Restore original form rows on narrow/disable,
no native data writes. Settings → Aftermarket → Panels preference persists
via rules.json and existing Apply/Cancel handling. No OBS fork.

RED missing API, then color row and stylesheet-backed swatch regressions;
GREEN actual geometry, narrow restore, value/signal, hidden row, replacement
container, color packing, adjacent groups with independent collapse,
settings persistence. Final 37/37 CTest passed. Actual isolated OBS 32.2.0
source dialog synthetic fixture: narrow 466px/8 rows, wide 1278px/3 columns,
native slider setting saved 42, native checkbox reveal created Extra value
and rebuilt form still 3 columns. Real native Color Correction filter:
1267px/3 columns (info plus packed grid, including two color controls),
455px/9 native rows. Final ordinary exit 0. Earlier source fixture failed
registration (missing width/height) and crashed after adding dimensions
without render callback; corrected synthetic fixture with no-op native
custom renderer, final paths passed. Final run reported 5 unattributed
libobs memory leaks (earlier 2); attribution unresolved. Native screenshots
and log /tmp/aftermarket-property-columns-native-20261124/obs-style.log.
Group packing/collapse verified in Qt fixture only. RTL, other platforms,
HyperShader-specific forms and complex nested groups not independently
tested. No production install/push. Existing unrelated src/plugin.cpp
comment remains unstaged.


## Consolidated Tools menu — 2026-11-24

One OBS-registered Tools action "Aftermarket" with owned native submenu;
seven visible commands in active mode, ordered workspace (Find Sources,
Dock Layouts, Cue Deck, Action Strip), inspector (Inspector, Panels), recovery
(Emergency restore). Panels retained as direct inspector panel shortcut.
Safe mode hides other commands and separators, leaves one Resume UI
customizations command accessible; same actions preserved across suspend/
resume. Other plugins' Tools actions untouched, including Source Dock.
Stable object IDs aftermarket-tools-*; cleanup removes only owned menu/actions.
Documentation paths updated. RED missing ToolsMenu, GREEN Qt test single
anchor, native action identity, action dispatch, frontend-ready gating,
hamburger compatibility, safe mode/resume, destruction. Actual isolated
OBS 32.2.0 native probe confirmed single top-level entry, seven commands,
Quick Find opening, emergency marker creation with only Resume visible,
resume marker removal with seven commands restored, third-party Source
Dock entry unchanged throughout, normal exit 0, two unattributed memory
leaks. Evidence /tmp/aftermarket-tools-menu-native-20261124/obs.log.
No install or push; other plugins not modified.

## Unified Workspace — 2026-11-24

Replaced seven active Tools commands with Workspace, Find Sources, Emergency
restore. Resume alone in recovery. Existing Inspector renamed Workspace;
native Dock layouts and Cue Deck managers converted from standalone windows
to actual QWidget tab pages, not launcher buttons. No duplicate manager
paths retained; existing Action strip and Panels tabs unchanged. Layout
mutations refresh dependent cue labels and action strip; layout list/undo
refresh on show. Checkpoints and optional Scene Collection Manager remain
accessible from Dock layouts. Native Settings page remains separate.
Emergency restore rejects workspace-owned modal dialogs (QObject ancestry
across window boundaries) before deleting the workspace; first native
modal test aborted on the QWidget ancestry check, corrected run exited 0.
Focused regression tests and full 38/38 CTest passed; isolated OBS 32.2.0
probe verified three commands, seven tabs, saving layout, opening checkpoint
dialog, embedded Cue Deck, emergency with open checkpoint, resume and
persisted layouts. Cue dispatch from embedded page tested in Qt fixture.
Two unattributed libobs leaks remain. Native evidence
/tmp/aftermarket-unified-workspace-20261124/obs-recovery2.log; docs screenshot
replaced. No production install or push.

## Installed current workspace and companion fork — 2026-11-24

Explicit install request completed: rebuilt Aftermarket 70372b0 plus the
pre-existing unstaged comment, 38/38 CTests passed; Source Dock workspace-api
0a37ed0 built and ABI/cadence/visibility/resolution tests passed. Installed
both binaries atomically in the existing user plugin directories. Previous
binaries preserved outside OBS search path at
~/.local/share/aftermarket/rollback/current-install.MoapGJ.
Built and installed SHA-256 values match (Aftermarket 70498fadd42e8cdeacfa2065b72219134625aa85e5baacd8d25f64429b0a980d;
Source Dock cfd026077a5ddc4240fa603c87589bd0d14d91311fd07d0d90a5ac688cee00d3).
No missing shared libraries. Production OBS was closed; user scene/settings
files untouched. Copied installed modules to disposable profile, verified
Workspace and Quick Find plus native pin API and companion module loading
(Audio Monitor, Scene Collection Manager, Frame Interleave); OBS exit 0.
Evidence /tmp/aftermarket-installed-docs-20261124/obs.log. Refreshed seven
Workspace tab images, Quick Find, actual responsive filter controls; audited
README, user guide, dock layouts, CI and historical dock design. Relative
file-link checks passed; historical screenshots not all recaptured. No push.

## 2026-11-25: native source/filter property preset footer

User requested named presets in the blank native Properties and Filters
footer beside Defaults, inspired by CodeYan/source-defaults (GPL2 upstream
3ce4850 reviewed; no upstream code copied). Implemented independent
Aftermarket adapter, no companion dependency. Dropdown, explicit Load,
Save new, overflow Update/Rename/Delete/Undo last load. Exact native
source/filter type ID namespace; no automatic defaults, scene transforms,
audio routing or filter-chain copying. Owner-only atomic JSON store
property-presets.json; max 1 MiB per preset / 16 MiB file, preserve corrupt
store, names bounded, explicit update/delete confirmation. Settings may
contain credentials and media paths; not encrypted; warning in save prompt.
Native source dialog uses same settings object and native OK/Cancel;
filters apply live with explicit footer-local undo, guarded against later
settings changes, not a native global undo entry. Selection uses exact
localized native dialog title, retained UUID, visible native view, native
filter list OBSSource QVariant and last active list; ambiguous/unsupported
and deferred-update editors fail closed. Transition dialogs not supported.
Footer/prompt teardown owned by adapter, restores native button box.
Actual Linux OBS 32.2.0 native test first failed because source Defaults
was not standard Qt button role; corrected using actual ResetRole and
native button-box layout. Source fixture initially shared settings object
between sources, fixed separate allocation. RED missing store header;
GREEN store unit tests including corrupt preservation, permission and
reopen. Full CTest 39/39 /tmp/am-preset-final-ctest.log 10.23s.
Native probe /tmp/am-presets-native.dvNEFq/obs.log 18/18 checks and exit0:
source save/cross-source load/Cancel restore/OK commit, filter type
isolation/save/load/undo, native rename/update/reload/delete. Two
unattributed libobs leaks; Xvfb preview rendering artifacts, footer
positions verified. Mixed audio/video list switching, deferred editor,
other OS, recovery with preset prompt open and current Colorway theme
not independently qualified. Native test fixture retained in tests/native.
README/user guide updated. Existing unstaged plugin.cpp comment preserved.
User OBS running; no installation or push. Follow-on: explicit opt-in
new-source default assignment, with native creation vs collection load
and duplication distinction; do not silently apply automatic defaults.

### Preset scope decision — 2026-11-25
User explicitly declined automatic defaults. Keep presets named and explicitly loaded by the user; do not apply them automatically on source/filter creation or add Source Defaults template-filter behavior. Earlier automatic-default follow-on is superseded.

## 2026-11-25: whole filter chains and portable preset files

Explicit-load-only scope preserved. Same footer, overflow toggle Whole
filter chain (available even with no selected filter); dropdown, Save,
Load, Update/Rename/Delete/Undo and Import/Export operate on active scope.
Chain namespace shared across parents; exact filter IDs, order, names,
enabled state, user settings serialized, max 64 entries / existing 1 MiB
payload bound. No UUID/private/hotkey copying. Validate all registered
filter types and AV capabilities (same native mask/audio-only exception)
before constructing; reject nonduplicable filters. Precreate private
filters, explicit confirmation and compare original objects/settings,
then remove/add via native APIs and verify order; best-effort rollback
with retained originals if attachment fails. Undo retains original refs
until dialog closes, verifies current and detached original snapshots,
restores identity/order, including empty chain. No native global undo
or atomic render transaction; plugin-specific attach/detach side effects
and plugin initialization/external resources not fully verifiable.

Versioned aftermarket-preset JSON envelope stores exact settings string;
validate scope/name/payload, size and format; import only adds, duplicate
prompts new name, no automatic application. Export NewOnly, owner-only
permissions, no clobber, no encryption. Picker/prompts heap-owned by
footer. Existing corrupt store preserved. No auto defaults.

RED property-presets test missing export/import APIs; GREEN focused
store tests including exact roundtrip, duplicate, wrong type, malformed
and empty chain. Full CTest 39/39 /tmp/am-chain-final-ctest.log (10.18s).
Native OBS 32.2.0 /tmp/am-presets-native.njl9zs/obs.log: 41/41 checks,
exit0, two unattributed libobs leaks. Prior individual source/filter tests
remain green; whole chain save/export/delete/import, no auto apply,
cross-source replacement confirmation, order/settings/disabled state,
fresh UUIDs, source unchanged, undo original UUID/settings, missing plugin
and incompatible audio filter rejection preserving target, empty target
load/undo. Linux/Xvfb only; mixed AV chains and third-party special filter
initialization not separately qualified. Docs updated. Production OBS
running untouched; no install/push. Prior unstaged plugin.cpp comment
preserved.

## 2026-11-25: dismiss Add Source and Quick Find on outside click

Use Qt native popup window flags for both compact pickers, preserving
Add Source's WindowModal exec/accept/reject lifecycle, real native controls,
owner geometry, and thumbnail refresh. Quick Find now frameless; popup
stack keeps nested context menu and Add Existing type dropdown working.
No change to native fallback picker. RED focused outside-press tests failed
both; GREEN offscreen and Xcb focused tests (including nested Quick Find
menu), full CTest 39/39 in 12.27s. Native XTest real mouse probe in isolated
OBS 32.2.0 /tmp/am-popup-native.Fpqr64/obs.log: 11/11 checks, exit0;
inside clicks, nested combo, outside dismissal without source creation,
both reopen, native Color source creation. First fixture opened too early
via action at startup and first Add popup disappeared; retest after startup
settled via native toolbar button passed. Two unattributed shutdown leaks
and existing source-clear warning in isolated run; other platforms and
special naming dialogs not independently qualified. Docs updated.
Preserve preexisting unrelated plugin.cpp comment.

## 2026-11-25: bound native panel animation workload

User wants panel animation not to interrupt main thread. QWidget layout,
painting and grab must remain on GUI thread. Replaced per-frame dock
maximumHeight property animation with elapsed-time sampled QVariantAnimation:
five possible height updates over 165 ms, no replay of missed steps,
skip unchanged dimensions. Hidden content stays hidden until expansion
finishes; restore original constraints and show content on completion or
interruption. Reverse during expansion settles old bounds before recollapse.
DockFaces coalesces title updates and skips flip snapshot decoration above
1 Mi physical pixels per image or known native/GPU widget surfaces.
Regular flips remain two GUI-thread snapshots and paint-only overlay.
No background QWidget access or hard frame timing guarantee.

RED deterministic height update count and oversized flip tests failed old
implementation. GREEN bounded count, exact constraints, reverse/recovery,
native-surface skip and existing face tests. Full 39/39 CTest passed
(/tmp/am-panel-final2-ctest.log). Actual OBS 32.2.0 isolated Xvfb matched
probe before /tmp/am-panel-motion.TJVGQ7/obs.log and after
/tmp/am-panel-motion.iTP5SO/obs.log: collapse resize events 10 -> 5,
expand 11 -> 8; sampled max heights 11 -> 6 both. Three native checks
passed each run, exit0, two unattributed leaks each. GUI heartbeat
largest gap collapse 10 -> 21ms, expand 11 -> 10ms; preview resize
0 -> 0 collapse, 0 -> 2 expand. Single-run timing mixed, no claim of
eliminating stutter or reducing overall render latency. Native tests
predate minor root native-surface guard refinement (unit tested).
Docs and probe preserved. OBS running, no install or push.
Existing unstaged plugin.cpp comment preserved.

## 2026-11-25: responsive horizontal audio mixer grid

User asked for a grid when room permits. Auto grid defaults on inside the
existing AudioBus/front-control integration; persistent toggle in mixer
title overflow. Horizontal native hMixerScrollArea/hVolumeWidgets
TopToBottom QBoxLayout only (installed OBS 32.2 has unnamed layout).
2–4 columns based on viewport, minimum 240 logical px per native channel
or larger actual minimum, 6px spacing. Narrow returns original list;
vertical-fader mode unchanged. Keep original native box, native source
widgets, parent, meters, faders and controls; reversible nested grid.
Preserve native stretch/alignment on restoration. Coalesce dock resize
65ms; stable grid not rebuilt by ordinary polling. Reconcile native
reinsertions/deletions through existing refresh; manual UUID ordering,
reset, detach and preference persistence covered. No changes to routing,
gain or OBS source settings. Native test first found unnamed layout, then
isolated OBS defaulted vertical despite config; corrected to use actual
native toolbar orientation. Unit RED failed missing grid; GREEN focused
front-audio-controls including grid drag/order/reset, resize debounce,
persistence, native reinsertion and stable layout. Full CTest 39/39
/tmp/am-grid-final-ctest.log. Real OBS 32.2.0 isolated Xvfb
/tmp/am-mixer-grid.HVqrpX/obs.log 10/10 checks, exit0; five sources
at 1050px into four columns; at 360px same widgets returned to native box;
wide reflow, native add/remove, gains unchanged. Screenshot grid.png in
same evidence directory. Two unattributed shutdown leaks. Native probe
floating horizontal mixer; manual ordering tested in Qt fixture, other
platforms not qualified. Docs updated. Existing plugin.cpp unrelated
comment preserved. Production OBS running; not installed/pushed.

## 2026-11-25: compact rotary channel arrangement

User screenshot requested dB under gain knob, pan/sync opposite native
mute/monitor, icon statuses. Adapter recognizes exact native horizontal
VolumeControl layout (native volLabel, volMeterFrame, left two buttons,
nested header/body), active gain knob property and pan/sync knob preference.
Reversible nested center with original frame and dB label; right-side
original adjustment widget uses vertical dials, exact value spin hidden
only while compact. Right-click sync dial opens precise millisecond editor
(±999999, real native setter through existing spin callback); hover
reports values and both dials accessible names. Header name receives
reclaimed space without letting long names determine channel minimum.
Theme palette glyphs for exact native English Pinned, Active, Inactive;
retain actual native text and tooltip, restore width and paint for unknown
statuses. Native active is not audio signal level. Other layouts/narrow
under 145px, nonrotary and pan/sync slider mode revert to prior layout.
Original layout indices, stretches, alignments and widget identity
preserved. No duplicate volume control or audio routing changes.
RED missing arrangement, GREEN Qt fixture includes pin/active/unknown,
exact sync menu, restore/reattach and existing grid tests. Full CTest
39/39 /tmp/am-rotary-ctest.log. Isolated real OBS 32.2.0 native probe
/tmp/am-mixer-rotary.NWYt1V/obs.log 9/9, exit0: native five channels,
dB below gain, side alignment <=6px, actual Active icon, dB values,
precise sync 12345ms and reset, grid-to-list, unchanged gain and offset.
Actual list/grid screenshots in evidence dir; list visually inspected.
Earlier probe missed nested native layouts via QObject discovery; fixed
recursive QLayout traversal, verified geometry independently. Pinned
and Inactive icons unit/implementation only; no native pinned-state
fixture. Two unattributed shutdown leaks; other platforms/localized
statuses not qualified. Docs updated. Existing unrelated plugin.cpp
comment preserved. Production OBS running, no install or push.

## 2026-11-25: endless sync encoder

Replace the absolute ±2000 ms sync dial with a QDial subclass using the
actual existing ±999999 ms offset range. Relative vertical drag and wheel
(10 ms/pixel or detent, Shift 1 ms), arrow keys, page steps; accumulate
partial wheel deltas. Press does not change offset. Theme style renders
a wrapping 360 ms indicator; numeric offset saturates at limits, never
wraps. Cancel drag on hide, disable, ungrab, window deactivate. Release
resync queued to avoid reentrant teardown. Exact right-click editor,
native setters, debounce persistence, pan and layout unchanged.
RED: external 12345 ms clipped on old dial. GREEN: beyond ±2s, relative
drag/no jump, partial wheel, Shift, limits/reverse, keyboard. Full 39/39
CTest /tmp/am-encoder-ctest.log; real OBS native rotary probe 10/10
/tmp/am-mixer-rotary.mFj1kE/obs.log exit0, exact 12345 -> wheel 12355 ->
drag 12775 -> reset, original gain and geometry retained. Input is
relative vertical drag/scroll, not cursor warping or angular mouse
tracking. Production OBS running; no installation or push. Existing
unrelated plugin.cpp comment preserved.

## 2026-11-25: snapshot-free mixer reveal and shared motion budget

User requested noninterrupting mixer flip and plugin-wide motion upgrades.
Remove both synchronous QWidget::grab captures and projective texture paint
from DockFaces; native destination switches immediately, a paint-only
click-through folding reveal opens over it over 210ms. Six elapsed-time
updates maximum; dirty old/new curtain regions only, no replay, no graphics
effects/native overlay surface, cancellation on resize/hide/theme or rapid
reversal. Native page root supported by parenting decoration inside the
destination, never over a separate native child; reject GPU/paint-on-screen
or nested native child surfaces, AA_NativeWindows, and >1 Mi physical
pixel area. Qt GUI thread remains necessary for live page switch,
routing refresh, layout and ordinary paint. No assertion of zero GUI
latency or audio/video timing guarantee.

Shared MotionFrameBudget for dock collapse/expand (five updates) and reveal.
MotionToolButton shared paint-only 132ms palette feedback for owned dock
header controls, AudioBus switch, Studio and Action Strip dock toggles.
Only visible active timers, retarget from current value. Controller cached
motion policy avoids file reads on animation ticks; rules watcher updates
policy, safe mode/reduced motion settle or cancel. Menu artwork adds fade
(opacity only) and lift (vertical rise), 33ms timer, active/final icon
regions only, no idle hover motion for fade. Existing gradients and OBS
native actions preserved. No unrelated picker comment staged.

RED /tmp/am-flip-red.log: synchronous destination paint regression exposed
old snapshot capture. GREEN focused tests incl. exact frame budget, no
sync paint, native-root/nested-native distinction, cancellation, header
feedback idle/hide and motion off, fade/lift rendered menu frames.
Full CTest 39/39 /tmp/am-motion-native-root-ctest.log (16.99s).
Native OBS 32.2.0 docked mixer /tmp/am-mixer-flip.wUv20R/obs.log:
7/7, exit0. Both real switches zero synchronous paint events, alien overlay
inside real native page root, rapid reverse one overlay, settled and
original widget identities intact. Initial native probes (floating/docked)
skipped animation because both roots had WA_NativeWindow; diagnosed and
corrected by parenting inside destination; final native test docked only.
Observed dispatch ~2.8/2.0ms in final probe, not a benchmark: host load
~112 on 16 logical CPUs with multiple preexisting OBS sessions. Five
unattributed shutdown allocations; no other platforms or exact user
theme qualified. Prior flip screenshot documentation removed as stale.
Built, not installed or pushed; existing OBS instances untouched.

## 2026-11-25: gradient motion patterns and dock title accents

Extend existing GradientSpec/Layer/shared 33ms clock with flow (default),
reverse, bounce (cosine ping-pong), breathe (brightness modulation),
shimmer (narrow highlight from first two palette colors), static. Shared
linear/conical pattern rendering for tracks, progress and rotary gain
rings. Optional 2px native dock title underline, default off; use actual
content geometry, skip floating/custom/vertical/unsupported title
geometry. No replacement titlebar or input interception. Global pattern
and period shared across enabled targets, not per-target. Static stops
decorative phase updates while integrated meter and separate native meter
color consumers remain independent. Both Workspace and native settings
use validated pattern selection and titlebars toggle, existing transaction
semantics. Older settings retain Flow. Docs updated.

RED new gradient/title fixture and native settings tests failed old
implementation. GREEN all six patterns tested for changing/stable pixels
on progress/title overlays, geometry and identity, invalid pattern,
reduced motion, float/redock and removal. Existing slider native thumb
seam and input tests retained; both editor persistence tests passed.
Full 39/39 CTest /tmp/am-pattern-full-ctest.log (19.52s).
Real isolated OBS 32.2.0 /tmp/am-title-gradient.kCGIgs/obs.log 8/8,
exit0: native Sources dock shimmer pixels, title/content identity,
live Motion off and title accent off via rules watcher. Screenshot
title-gradient.png in evidence directory. Two unattributed shutdown
allocations. Other title layouts, all patterns on real OBS slider
hardware and cross-platform behavior not individually qualified.
Built not installed/pushed. Existing unrelated plugin.cpp comment retained.

## 2026-11-25: command center and first Source Inspector slice

User approved Source Inspector Dock review direction and requested VS Code-
style centered command field with @ search and / hotkeys/commands. Implement
reversible theme-native QLineEdit launcher in actual spare menu bar interval
(max420px/min180px) between visible actions and corner widgets, not OS window
decoration. Popup owns editable search and results, native popup outside
dismiss, arrows/Enter/Escape, no default conflicting shortcut. Tools submenu
fallback when narrow/native bar. Empty palette no catalog enumeration;
@ and bare text use existing bounded QuickFind ranking; / named commands
Workspace, Find, Source Inspector + existing stable NativeActionBridge
hotkeys, all hotkey executions require nonmodal confirmation default No.
Callbacks queued after popup closes; revalidate native identity. No shell
or automatic commands. Search source opens pinned inspector without scene
switch; scene/filter retain existing QuickFind behavior.

Register native Source Inspector dock via obs_frontend_add_dock_by_id.
Independent implementation, no imported upstream code. Single selection,
Studio preview, groups bounded; source UUID plus containing scene UUID/item
ID for transform context. Explicit source pin from search has no arbitrary
item transform. Pin, unpin, removed target/collection cleanup, native
properties/filters buttons, source type/dimensions, read-only transform and
lock, searchable filter names/enabled, on-demand bounded usage paths using
existing QuickFind catalog. Native selection model signal coalesced 40ms,
frontend scene events and 750ms visible-only fallback; hidden timers stop.
No setting mutation by inspector itself. Recovery removes owned dock/palette.
Source Inspector Dock upstream reference:
https://github.com/prgmitchell/source-inspector-dock (GPL-2.0-or-later).
Accepted follow-on: pinned source property editor from upstream OBS pinned
shared/properties-view with compatibility/licensing review; property search,
explicit transform presets with separate scene-item semantics, inline filter
add/remove/order/enable, native global undo, Quick Find and source context
menu inspector action. Reuse Aftermarket presets and layouts rather than
duplicate. Native editor integration/build qualification is not finished;
repo has no root LICENSE at inspection, settle before incorporating GPL
code. No upstream dependency or code copied in this slice.

RED command-center test missing implementation; GREEN fixture includes gap,
narrow fallback, lazy catalogs, query modes, confirmation cancel/accept,
no-match no-action, teardown. Full 40/40 CTest
/tmp/am-command-final2-ctest.log (15.15s); prior full run revealed flaky
two-frame gradient comparison, sampled multiple phases (three repeat
passes), no production gradient change. Isolated native OBS 32.2.0
/tmp/am-command-native.wanmJr/obs.log 14/14, exit0, real centered field
no menu overlap, @ result pinned source, stable across selection, unpin
follows selection, item context, real registered test hotkey confirm and
decline, exactly one callback, removed target clears. Screenshot
/tmp/am-command-native.tv6KMS/command-center.png visually checked from
first native run. Two unattributed shutdown allocations. Native test
does not qualify all layouts, custom themes, multi-selection/group
edge cases, embedded editing or actual native property-dialog opening.
Docs updated. Production OBS untouched; no install/push. Preserve unrelated
unstaged sourcePicker comment.

## 2026-11-25: inspector transform presets, inline filters and native history

User approved next inspector editing slice. Independent public SDK
implementation, no upstream source copied. Reviewed upstream
cmake/obs-properties.cmake: separately compiles OBS 32.2.1 property
editor from SHA256-pinned archive with patch and Qt support sources.
Installed OBS 32.2.0 binary nm -D -C exposes no OBSPropertiesView
symbols; local source tree is dirty 31.1.1-2-g523ddeec9, not suitable
as a pinned matching editor dependency. Repo has no declared root
license. Defer embedded editor/property search until version-qualified
build and licensing decision; do not substitute a partial property
renderer or use private ABI offsets.

Use existing PropertyPresets store separate transform:v1 scope.
Strict bounded versioned transform JSON (position, scale, rotation,
alignment, bounds type/size/alignment, crop-to-bounds, crop).
Editable preset name, explicit save/load/delete (confirmation for delete,
no overwrite); theme icons and accessible names. Only unlocked top-level
non-group scene items; pinned shared source lacks transform context.
Read group child transform context using obs_group_from_source but do not
edit group transforms. Stable scene/source UUID + item ID and actual
selection revalidation at action time. Preserve source settings and identity.
Filter list stable UUID, checkbox enable state and native same-category
up/down using obs_source_filter_set_order. Native add/remove and properties
still via original dialogs. No periodic disk reads for presets.
Register one native nonrepeatable undo/redo entry for each changed
transform load, toggle and reorder, via obs_frontend_add_undo_redo_action.
Callbacks carry serialized expected/desired states and collection identity,
resolve live IDs without dock lifetime, refuse stale/locked/missing targets.
Native history can consume a skipped entry; no mutation on stale replay.
No audio/video-thread work or new polling. Queue list refresh to avoid
rebuilding inside itemChanged.

RED inspector-edits test missing implementation; GREEN strict codec
roundtrip and malformed validation. Full CTest 41/41
/tmp/am-inspector-final-ctest.log (16.51s).
Native real OBS 32.2.0 /tmp/am-inspector-edits.aSuur6/obs.log 16/16
exit0, cross-item preset load, lock refusal, actual Edit-menu native
undo/redo for all three operations, stale transform undo/redo refused,
filter identity preserved through native reorder. Initial test used wrong
actionUndo/actionRedo (secondary); corrected to actionMainUndo/Redo.
Prior 14/14 /tmp/am-inspector-edits.2bTT5c/obs.log, screenshot inspected,
then compacted preset buttons and added two stale checks. Two unattributed
shutdown allocations. Group editing, actual mixed AV reorder, other
platforms, embedded properties, filter create/delete undo not qualified.
Docs updated. Built not installed/pushed. Preserve existing unrelated
plugin.cpp comment.

## 2026-11-25: inspector filter membership with native history

Continue accepted Source Inspector scope: add and remove existing-source
filters inline, no external editor import. Theme-native plus and trash
controls, compatible registered filter-type picker, unique default name,
explicit shared-source removal confirmation default No. Capture parent
UUID and revalidate current selection/pin and visible dock on acceptance.
AV compatibility matches libobs; reject disabled/nonduplicable and
deprecated on creation. Native save-source snapshot bounded 1 MiB,
retain exact raw serialized JSON in history; no disk persistence or
retained deleted filter references. Undo/redo attach using native
obs_load_private_source (project filter loading semantics), validate
UUID and type, set original native index, invoke source load. Unrelated
attached filters are never rebuilt. Detach checks expected chain and
serialized filter state; refuse stale data/name/UUID collisions, missing
or incompatible targets. If another owner still retains detached UUID,
restore refuses rather than creating an ambiguous replacement.
Recreated object is not identical runtime instance; transient GPU/DSP
state not preserved. Arbitrary third-party save/load side effects and
mixed AV or special plugin state not independently qualified.
Existing native dialog remains fallback for unsupported filters and
full property editing. Embedded native property editor/license/version
dependency remains unresolved.

RED native probe /tmp/am-inspector-edits.O30fGa/obs.log missing add/remove.
First GREEN all 27 checks /tmp/am-inspector-edits.Cw8v96/obs.log but
harness count incorrectly expected 26; fixed and extended tests for stale
redo, second restore and stale selection. Full CTest 41/41
/tmp/am-membership-final-ctest.log (15.20s). Final isolated OBS 32.2.0
/tmp/am-inspector-edits.HO9Y8e/obs.log 30/30, exit0: compatible catalog,
actual add/undo/redo UUID, cancel/remove/undo restoring changed gamma,
disabled state and position, redo, unaffected original filter references,
stale edited filter redo refusal and selection-change confirmation refusal.
Two unattributed shutdown allocations. No production session touched.
Docs updated; built not installed/pushed. Unrelated plugin.cpp comment
unchanged.

## 2026-11-25: compact mixer parity for side-by-side channel strips

User requested same improvements in horizontal mixer (side-by-side native
vertical-fader channels). Actual OBS 32.2.0 probe
/tmp/am-column-inspect.x662ZT/obs.log showed capped 110px native strip,
separate status/name/dB/vertical meter/mute-monitor rows, and hidden
sync dial at narrow width. Match exact native six-item structure,
retain gain and meter objects. With Pan and sync as knobs enabled,
status icons and aligned centered pair of adjustment dials below
mute/monitor (52px control group); exact sync popup retained. Only
integrated rotary gain/meter moves dB directly below gain and groups
controls at top with trailing stretch. Restore captured frame stretch,
alignment, native dB slot, control constraints and status when switching
mode/detach; unsupported layouts use previous fallback. Nonintegrated
full-height faders retain native placement.

Reuse existing Auto mixer grid preference and reversible nested grid for
visible vMixerScrollArea/vVolumeWidgets horizontal box. Wrap only compact
integrated strips with capped widths, at least two columns, all rows fit
available viewport height, and only when count exceeds available columns.
Otherwise restore native horizontal scrolling; no new timer, routing,
meter, graphics or audio-thread operations. Existing horizontal-fader
grid unchanged. Unit RED /tmp/am-columns-red-build2.log then focused
front-audio-controls fails hidden sync; GREEN geometry, gain, status,
knob-off and detach restoration. Native initial rotary columns 10/10
/tmp/am-mixer-columns.44Fx1a/obs.log; new grid RED
/tmp/am-mixer-columns.ZGoDxO/obs.log. Final native 13/13
/tmp/am-mixer-columns.LetmiL/obs.log (360x580 five strips 3x2,
360x260 native row, order, exact and relative offset, gain unchanged).
Original horizontal-fader native probe 10/10
/tmp/am-mixer-rotary.CF9xxP/obs.log. Full CTest 41/41
/tmp/am-columns-final-ctest.log (15.15s). Both probes exit0 with two
unattributed shutdown allocations. Screenshot inspected and saved to
README. Live orientation switch with existing grid and other themes/
platforms not independently qualified. Production OBS untouched, no
installation or push. Unrelated src/plugin.cpp comment preserved.

## 2026-11-25: shared compact rotary appearance

User asked small pan/sync knobs to match large gain knobs. Extract common
ring/face/pointer paint helper into rotary-paint.h and reuse in gain
Gradient Layer and 24px CompactRotary QDial subclass. Gain retains current
gradient brush, meter scale and geometry. Pan uses center-out arc and
center mark; endless sync uses full circular track with 54-degree accent
segment and modulo-360 indicator, absolute signed offset unchanged.
Small knobs use active/disabled palette roles, focus ring and scaled
strokes. Static palette accent by design, no extra gradient timer or
audio-meter subscription; custom animated gain gradient not replicated.
Native QDial pan input and existing relative SyncEncoder input unchanged.
RED palette-accent pixel test fails old platform QDial. GREEN palette
change/render assertions plus existing native input and gain tests.
Full CTest 41/41 /tmp/am-small-dial-final-ctest.log. Native OBS 32.2.0
13/13 side-by-side /tmp/am-mixer-columns.uyvCVs/obs.log and 10/10
horizontal-fader /tmp/am-mixer-rotary.1eDEIy/obs.log, exit0; real
screenshot inspected, refreshed three README mixer screenshots. Two
unattributed shutdown allocations each as before. Production profile
and other platforms/themes not independently tested. No install or
push. Existing unrelated plugin.cpp comment untouched.

## 2026-11-25: configurable native tooltip maximum width

User requested enforce maximum tooltip width, implement and install.
Default 360 logical px; choose Native unlimited (0) or 160–640 in 20px
increments in Workspace → Menus & widgets and OBS Settings → Aftermarket
→ Menus. Store tooltipWidth in existing validated/atomic rules.json;
old configs default 360; settings Apply/Cancel transaction preserved.
Event-driven Qt QLabel/QTipLabel adapter on existing Controller filter,
only native Qt::ToolTip class; preserves original source text, native
palette/font and rich formatting. Fits natural width, wraps long text,
recalculates height and constrains to monitor width/position. Handles
native reuse and restores maximum width/wrapping when disabled, hidden,
safe mode or teardown. No new timers, audio/video path, global stylesheet
or custom tooltip window. Custom plugin/browser popups excluded; fixed
width rich content and over-height tooltips not fully qualified.

RED tooltip-width fixture reproduced oversized native tooltip.
GREEN Qt fixture long ordinary text, short tooltip, reuse, long filename,
rich text, adjustable width, invalid width, native off and safe mode
restore/resume; native settings Apply/Cancel persistence checked.
Full 42/42 CTest /tmp/am-tooltip-full-ctest.log (17.73s).
Isolated OBS 32.2.0 /tmp/am-tooltip-native.IAkBTW/obs.log 9/9 exit0:
real native dock QHelpEvent, width and screen bounds, short natural width,
live 220 setting via rules watcher, rich text, native restored. Actual
tooltip.png visually inspected. Two unattributed shutdown allocations and
other plugin shutdown warnings; no production profile launch or other
platform/multi-monitor setup qualified. Docs updated. Existing unrelated
plugin.cpp comment preserved.

## 2026-11-25: compact menu submenu placement

User reports only nuisance of compact menus is submenus overlaying the
next column. Retain compact column layout, native action identities and
native keyboard handling. Mark actual Aftermarket-reflowed multi-column
parents during their popup lifetime. Both short native children and
compact long children align vertically to their triggering row but choose
the full parent outer edge. Prefer nearest edge if both fit, otherwise
the fitting side, or greater available space when overlap unavoidable.
Use actual parent monitor; constrain geometry to available work area.
For long compact children reduce column count when doing so fits beside
parent and retains adequate vertical room, or keep native single-column
layout if suitable. No extra timer, custom menu or action proxy. Existing
Qt 6.4.2 private-layout ABI guard retained. Single-column parent and
unsupported Qt behavior remain unchanged.

RED focused menu-augmentation reproduced short child overlap on original
code (/tmp/am-submenu-red-build.log is build; ctest failed line 274).
GREEN short/long children on left/right monitor edges, actual Qt keyboard
opening, parent unchanged, no intersection, child action hit targets
preserved. Full 42/42 CTest /tmp/am-submenu-full-ctest.log (17.67s).
Real Qt X11 1600x1000 Xvfb menu-test
/tmp/am-submenu-final-xcb.log passed. Not a new native OBS integration run;
mouse-hover traversal between inner-column launcher and far edge, narrow
no-fit geometry, and multi-monitor placement not independently qualified.
Docs updated, local commit only; previous installed binary unchanged.
Existing unrelated src/plugin.cpp comment preserved.

## 2026-11-25: flat-only compact columns (supersedes outer-edge workaround)

User explicitly prefers no splitting of menus containing submenus.
Supersede 69af5f4's outer-edge placement and child column-budget logic
without rewriting history. Retain existing compact spacing and native
placement; only flat visible action lists eligible for Aftermarket column
reflow. Check actual visible actions after custom and explicit overflow
placement; generated More actions also excludes parent from splitting.
Leaf submenu catalogues remain eligible independently. Existing Qt ABI
guard, native overflow for extremely tall menus, root anchor and monitor
behavior preserved. No new setting or event path. RED menu-augmentation
failed hierarchical cols==1 on prior code, GREEN short/long leaf children
and left/right anchors, flat choice execution and explicit overflow parent.
Full 42/42 CTest /tmp/am-flat-menu-final-ctest.log; real Qt X11 fixture
/tmp/am-flat-menu-final-xcb.log passed. Not a production OBS launch.
Docs updated; built and committed locally, not installed/pushed.
Existing unrelated plugin.cpp comment preserved.

## Colorway third-party icon integration — 2026-11-25
Colorway owns the 65 supplied glyph designs, two ink variants, and exact
source/filter/dock identity registry. Aftermarket renders the optional registry
without changing stock OBS source categories or plugin binaries. Added optional
version-1 dockClasses recognition for SourceDock's actual Qt class, taking
precedence over its user-defined (potentially colliding) dock title. Existing
registries and absent artwork retain their fallback behavior.
Verified: Colorway 753 passing tests, one existing skip, Vite build; Aftermarket
42/42 CTests and full module build. Isolated OBS 32.2.0 with the real Source
Dock plugin loaded and dynamic dock "Icon Probe Source": 14x14 title glyph
matched all 196 RGBA pixels of the expected Colorway SVG in Rosé Pine — Pine;
Rosé Pine Dawn — Pine matched all alpha pixels and 190/196 RGBA pixels, the
remaining six differing by at most one RGB level from premultiplication rounding.
Both real theme palettes resolved; both isolated sessions freed OBS context.
Installed updated Aftermarket binary and Colorway plugin assets with rollback
copy of the previous binary; verified installed bytes. Existing user theme
files and scene/settings state were not rewritten for the probe.
Remaining: dialog/menu-action identities, transition consumer, other unmapped
glyphs and broader real-UI checks of sources, filters, and fixed-ID docks.

## Native plugin row icons — 2026-11-25
Extended the optional Colorway registry into the actual OBS SourceTree and
OBSBasicFilters dialog. SourceTree's AccessibleTextRole is the exact source
name (verified against upstream SourceTreeModel and OBSSourceLabel); resolve
through libobs to an unversioned source type ID, and retain the native icon
slot. Native filter rows carry OBSSource in UserRole; insert a mouse-transparent
16px glyph beside their existing name, leaving the checkbox and model intact.
Scoped layout/model/selection/palette events coalesce updates; no periodic
polling. Restore only our own decoration on safe mode/unload. Unmapped types
and native Sources icon visibility are preserved.
Verified: new regression test covers mapped/unmapped source rows, selection
polarity, filter insertion/removal, original pixmap/control restoration.
43/43 CTests and full module build passed. Isolated real OBS 32.2.0 with
installed Source Clone and emulens: newly created clone source and emulens
filter in native rows matched the selected registry SVGs pixel-for-pixel in
Rosé Pine and Rosé Pine Dawn. Both isolated sessions shut down normally,
reporting the previously observed three unattributed memory leaks.
Tools menu, scene transition selector, native filter add menu, and Unscene's
nested source rows are not integrated in this slice.

## 2026-11-25: correct compact rotary appearance and interaction against actual theme

User rejected previous 24px compact dials and clarified interaction as well
as appearance must be theme-aware. Inspected read-only live OBS mixer crop
/tmp/am-user-mixer-left.png (Fluffy Dark Colorway, density -2): gain's
luminous inner ring, tinted meter scale and visible pointer contrasted
with small dark-on-dark native-style tracks. No invented replacement
style: reuse gain palette gradient stop derivation, muted accent blend,
ring/face painter and relative x-y direction. 32px small knobs with
muted theme accent outer reference scale, gradient inner indicator,
legible pointer; no fake peak meters. Pan center-out, sync full circular
endless indicator, all paint from actual palette/group. No extra clocks;
custom animated gradient and meter remain gain-only. Pan and sync
share no-jump relative drag (up/right increases), Shift one tenth;
pan 150px full span, bounded balance, native wheel/key retained;
sync 10ms/combined pixel and 1ms Shift, existing wheel/key/exact popup
and clamps unchanged. Reversible spacing of native column mute/monitor
buttons derived from actual widths; no native button replacement.
Other ongoing plugin icon work committed separately during this task;
preexisting plugin.cpp comment left unstaged.

RED focused contrast test failed old 24px geometry. GREEN real dark
palette tinted outer track + pointer pixel checks, palette switch,
relative pan and sync diagonal drags, no press jump, Shift, native
button spacing restoration. Existing gain knob and meter tests passed.
Full 43/43 CTest /tmp/am-dial-style-final-ctest.log. Earlier default
theme native columns 13/13 and rows 10/10; first Fluffy Dark preview
failed alignment only, corrected spacing. Final isolated actual user
theme (copied theme assets, no production profile mutation) OBS 32.2.0:
13/13 /tmp/am-dial-fluffy-final.SKT2as/obs.log and 10/10
/tmp/am-dial-fluffy-rows.sGwUDd/obs.log; inspected both real screenshots
and updated README captures. Native probes exercised sync and layout,
pan diagonal input verified in Qt fixture, not independently native
audio source input probe. Other themes/platforms not individually
qualified. Build complete, local commit only; running production OBS
untouched; not installed/pushed.

## Restore the actual two-sided AudioBus flip — 2026-11-25
User rejected the curtain reveal introduced in 6f3039e. Restore the
original two-face projective geometry and 210ms InOutSine timing from
4142f4d/bd9f386, retaining the destination-root overlay, click-through
behavior, cancellation on hide/resize/theme/motion/reversal, physical pixel
budget and native child/GPU exclusions. Capture each face exactly once per
switch, no recapture or layout mutation during frames. If unsafe, switch
immediately, never substitute a different visual. Preserve the design contract
when optimizing; a changed silhouette or motion is a design change, not an
optimization. No unrelated rotary/icon or user configuration changes.
RED: deterministic painted-frame test failed on the curtain's missing
outgoing face. GREEN: outgoing contraction/skew, blank edge-on midpoint,
opposite incoming skew/expansion and no recapture during animation.
43/43 CTests, full build, 8/8 actual OBS 32.2.0 native probe checks.
Evidence /tmp/am-mixer-flip.ZqWljS: actual 344x202 native mixer/AudioBus
frames at 0/70/105/140/209ms; one root paint per face each switch; observed
dispatch 26.664ms first switch / 1.541ms reverse, not a latency guarantee.
Isolated profile has no representative full populated production mixer.
OBS exited normally, two unattributed shutdown allocations. User's live
OBS process not restarted. Preserve prior installed module for rollback.

## Compact side-by-side mixer control alignment and source menu — 2026-11-25
User requested vertical ellipsis instead of native VolumeName down arrow
and side controls around gain. Preserve the already-good stacked-channel
layout. Integrated rotary side-by-side strips now reuse the original
mute/monitor layout as a left vertical stack, original frame and dB label
in the center, and unchanged compact rotary dials as a right vertical
stack. Restore original width, button margins/spacing/direction/alignment
and native layout slots on fallback/detach. Native 110px cap cannot fit
the preserved targets; measured strip width was 138px. Grid row fit uses
actual size hints instead of the obsolete 180px floor. No gain styling,
drag sensitivity, DSP, routing or flip geometry change. Ellipsis replaces
only the verified OBS 32.2 VolumeName indicator paint; pixel-aligned dots
remain separate under binary rasterization. Existing native menu click,
text, accessibility and channel ordering unchanged.
RED: old arrow and below-gain controls failed pixel and position tests.
Native first attempts caught joined dots and outdated grid row floor.
GREEN: 43/43 CTests and 15/15 real OBS 32.2.0 checks, including actual
five-channel side placement, three separate dots, native menu opening,
precise sync editor/relative encoder, grid wrap/order/short-dock fallback
and unchanged source values. Evidence /tmp/am-mixer-columns.HImAij.
Default native theme in isolated probe; user's exact Colorway theme and
live populated mixer not separately measured. Existing README images
predate this layout. No unrelated plugin.cpp comment staged.

## Mixer knob reset gestures and menus — 2026-11-25
User requested middle click or double click to reset and context menu
actions. Chose double-click to preserve existing middle-button drag.
Gain resets native OBS fader deflection to unity (verified 0 dB and source
volume 1.0), pan to 50% and sync to 0 ms. Reset uses native slider/dial
value signals and existing setters; no gain curve, styling, layout or
routing changes. Gain right-click retains the actual synchronous OBS
VolumeControl channel popup and appends reset; pan has a reset menu and
sync retains its exact millisecond editor. Enabled-state guards preserve
locked gain and disabled mono pan. No speculative augmentation of unknown
context menu implementations. Focused tests failed before implementation,
then passed. Full build, 43/43 CTests, 17/17 real OBS 32.2.0 native checks
including actual double-click and context-menu resets of all three source
values, original menu actions, relative drag, encoder, layout and grid.
Evidence /tmp/am-mixer-columns.Wu6XOz. Isolated side-by-side mixer runtime;
other orientation uses same controls but was not separately probed this
turn. Unrelated plugin.cpp comment left unstaged.

## Orientation-aware gain-face control spacing — 2026-11-25
User clarified horizontal mixer means side-by-side channels (vertical native
faders): mute/monitor above gain and pan/sync below. Vertical mixer means
stacked channels (horizontal native faders): preserve left/right pairs.
Align the outside edges of each pair to the integrated gain face (62px
painted diameter), rather than crowding controls at the center. Preserve
existing gain/32px dial sizes, native interactions and theme-derived paint.
Side-by-side channels return to the native 110px maximum width. For stacked
channels a common grid row holds the native button layout, gain frame and
adjustment dials; dB label in a separate center-column row. Restore original
layout slots and button alignment/spacing when leaving compact mode.
RED: geometry tests rejected old side placement and misaligned vertical
pairs. Initial native vertical probe exposed a 20px offset; replaced the
position calculation with the shared grid row. Final build and 43/43 CTests
passed. Side-by-side native OBS 32.2.0 probe passed 17/17 checks before the
vertical-only grid correction, including 110px width, knob reset menus and
wrapping (/tmp/am-mixer-columns.eYZcXN). Final stacked-channel native probe
passed 10/10 checks (/tmp/am-mixer-rotary.SvnVSu), five channels with pair
edges within three pixels of the gain-face bounds. No exact user-theme
runtime measurement this turn. Existing README screenshots predate this
layout. Unrelated plugin.cpp comment left unstaged.

## Mixer compact visual cleanup — 2026-11-25
User requested single-ring small knobs, no sync pointer, earlier grid wrap,
right-edge ellipsis, title styling instead of status badges, and two-line
horizontal title. Small dials retain the inner scale/face and pan pointer;
sync has only its accent segment. Existing gain paint and interaction
unchanged. Recognized native category text styles the full source name:
Pinned accent/bold, Active normal, Inactive muted; retain native label and
restore unknown states. Reclaim native header status spacer; two-line
side-by-side header uses full button text, bounded wrap/ellipsis, original
native action and drag handle. Ordinary fader floor unchanged; integrated
stacked rotary grid floor 156 logical px plus actual native minimum.
Corrected ambiguous pan tooltip (double-click reset; right-click options).
Focused RED failed on old outer ring; GREEN visual and state/layout tests.
Full build, 43/43 CTests, 17/17 side-by-side and 11/11 stacked native
OBS 32.2.0 checks. Full-width header measured 110/110 and 257/257 px in
respective orientations; two columns at 420px and single column at 280px.
Evidence /tmp/am-mixer-columns.f9FZHG and /tmp/am-mixer-rotary.ffF6Bo.
Default isolated theme, not exact user Colorway theme. Actual physical
right-click release without menu selection not separately tested.
Unrelated plugin.cpp comment remains unstaged.

## SVG Source and QAU icon identity — 2026-11-25
Colorway c723cc0 supplies both inks and exact svg_source input mapping.
QAU upstream QuickAccessDock is a Q_OBJECT content widget registered under
dynamic quick-access-dock_<id> dock IDs. Extend the existing SourceDock
class recognition only to that verified class. Fixture regression initially
failed on generic title glyph, then passed exact rendered ink and rename
invariance. 43/43 CTests passed. Actual third-party QAU and SVG Source
modules are not installed here; native end-to-end appearance unverified.

## 2026-11-25: private contextual notes with hover glyphs

User wants additional value rather than duplicating Scene Notes Dock/OBS Draw:
attach a note simply, read it from a small circled-help-style symbol.
Independent implementation, no upstream code imported. One plain-text note
per scene/source/filter/item identity, versioned local context-notes.json
(4MiB store, 4096 chars/note), owner-only atomic QSaveFile with immediate
QLockFile and compare-expected text; refuse corrupt store, stale concurrent
edit or invalid target. Keys UUID-based; filter includes owner UUID, item
includes scene UUID, item ID and source UUID. Collection change during editing
refuses save. Deleted targets retained in storage, not auto-pruned; notes
are local not encrypted, not in scene export or stream. No visual annotation
or broadcast drawing implementation; leave standalone drawing to OBS Draw.

No additional dock. Source Inspector source heading and transform context
right-click Add/Edit note, glyph only when note exists. Filter rows and
Quick Find/command center share theme-palette circled-info delegate with
native hit targets and hover tooltip, click glyph edit. Quick Find right-click
menu, command center @ right-click opens editor directly. Search note text
alongside catalog fields (scene/source/filter); item note stays in inspector
context, not yet indexed. Native OBS Sources/Scenes/Filters row glyphs and
direct native context actions are follow-on, not implemented. Explicit save
or cancel; blank save removes. Escaped literal plain text with native Qt
tooltip width. No new periodic disk reads or timers. Existing note store
reloaded on editor/catalog open and on mutation; inspector uses cached notes
and existing refresh. Emergency restore closes note editors.

RED missing context-notes header; GREEN store identity isolation, persisted
read, permission, stale write/corrupt refusal, 4096 limit, removal and
badge-only click behavior. Full 44/44 CTest /tmp/am-context-notes-ctest.log
(17.82s). First native probe 20/21 (test wrongly expected source search
not to return associated filter); corrected assertion and added scene note
coverage. Final isolated OBS 32.2.0 /tmp/am-context-notes.gtVNaI/obs.log
24/24 exit0: source note via command context, actual native tooltip and
literal HTML, note-content search, badge editing, separate item/filter
notes, unchanged filter enabled state, rename and deletion, scene note.
Actual note-badge.png and note-tooltip.png inspected. Native other themes,
native row decoration, item-note search, concurrent OBS instance UI refresh,
full collection roundtrip and visual annotations not independently qualified.
Docs updated. Built, not installed or pushed. Production OBS unchanged.
Preserve preexisting unrelated src/plugin.cpp comment.

## Palette-aware registered plugin glyphs — 2026-11-25
Colorway retains the exact original artwork, both fixed light/dark SVG
polarities, and v1 identity registry (no asset/format migration).
Aftermarket now shares alpha-mask tinting with bounded Qt pixmap caching
by asset identity/mtime, actual RGBA, physical size and device scale.
Native source/filter rows and dock titles use the actual foreground;
picker, inspector and Quick Find model decorations use normal/selected/
disabled palette roles and refresh only registered persistent indices on
palette/style/activation/enable/display-scale changes. Block widget
itemChanged signals during decoration-only updates (no filter edits).
No custom QIconEngine, native thumbnails preserved; stock QSS/MingCute
icons and unregistered plugin UI remain unchanged.
RED: three focused tests failed with old polarity-only renderer.
GREEN: 44/44 full CTests, fractional DPR/alpha/cache checks, open picker
retint with same-polarity foreground, disabled states, no item-edit signal.
Actual isolated OBS 32.2.0 in Gruvbox and Rose Pine Dawn: native Source Clone
and EmuLens rows matched palette-derived premultiplied RGB/alpha pixel
for pixel (delta 0), including live custom palette/selection updates.
Both sessions exit 0; existing unrelated system-plugin shutdown warnings.
Evidence: /tmp/am-palette-native.wSGYMD, repeatable
tests/native/run-plugin-icon-palette.sh. Actual theme chooser workflow and
other platforms not independently tested. No changes to user themes or
scene collection. Colorway docs e2e1205; existing plugin.cpp comment left
unstaged. No push.

## Narrow side-by-side mixer channel regression — 2026-11-25
User screenshot showed short-name Media strip narrower than neighbors,
integrated gain halfway down, dB in title and clipped sync spinbox.
Reproduced width-guard failure at 70px in front-audio-controls-test:
syncColumn previously restored native layout below 80px despite
integrated gain. Recognize native structure/orientation rather than
temporary assigned width; request measured compact minimum (floor 80,
bounded to native max) and restore original minimum on detach.
No gain geometry, source parameters or theme assets changed.
44/44 CTests, 19/19 isolated OBS 32.2.0 native checks with Fluffy Dark
and three differently named sources at requested 320px dock width.
Each strip 110px, gain frame y54, dB y132, sync y148, no clipped controls
within strips. Native horizontal scrolling remains available if needed.
Evidence /tmp/am-mixer-columns.5Qrbk2. Actual user session not restarted.

## Responsive property sections and preset overflow — 2026-11-25
User reported Camera Controls section stayed single column and overlapping
preset menu glyphs. PropertyColumns now scans native nested QGroupBox
forms within verified source/filter property views, using group content
width. PropertySections captures visibility of actual layout widgets at
collapse (not stale form row indices), retains hidden fields and skips
reflow while collapsed; expansion schedules reflow. Preset overflow uses
existing palette-aware DockHeaderButton More renderer, not text plus
native menu arrow. Native combo and preset operations unchanged.
RED group reflow test, GREEN 44/44 CTests. Real OBS 32.2.0 isolated fixture
with Fluffy Dark at density -2/font 10: 6/6 checks for actual native group,
wide columns, single ellipsis, menu opening, collapse and narrow expand.
Evidence /tmp/am-section-layout.CyaWjk. Synthetic native property source,
not user's physical camera. Actual user OBS left running.

## Responsive label alignment — 2026-11-25
Separate compact property runs had independent natural label and editor
widths. Share measured label budget and editor minimums within each form,
keeping original right alignment. Labels above 40% of compact cell width
remain native full-width rows. Existing widgets/values preserved.
RED unequal editor origins across runs; GREEN 44/44 CTests and 7/7
native checks, Fluffy Dark density -2/font 10: 102px labels and 285px
editors in each column of synthetic native camera properties.
Evidence /tmp/am-section-layout.PuU0J1. No physical camera accessed.

## 2026-11-25: native Scenes/Sources contextual note entry points

User asked to add notes after the Colorway icon palette changes finished.
Existing notes implementation was already installed and synchronized with
icon work; add direct native row affordances to remove inspector detour.
NativeNotes event-driven adapter shares ContextNotes store and editor.
Right-click actual native scene/source row adds note action to existing
popup; captured persistent index and UUID revalidated before editing.
Source row verified model accessible name agrees with native OBSSourceLabel
then resolves live source; scene row resolves unique live scene name.
Shared source/scene keys reused, not placement notes. Source glyph inserted
beside native visibility/lock widgets without replacing native controls.
Scene glyph uses spare space only, never replaces SceneRenameDelegate;
grid, narrow/long-name rows and inline rename skip glyph, context action
still available. Theme selection/disabled/active foreground, native
tooltip limit, only existing notes draw badges. Cached store mutation
notification plus native model/geometry events, no periodic timer.
Safe mode removes owned badges and note UI; native filter dialog unchanged.
No new broadcast output or visual drawing.

RED isolated native probe against previous binary failed missing menu
and badge, /tmp/am-native-notes.e6X9Ki/obs.log. GREEN native 11/11
/tmp/am-native-notes.YfV4Jy/obs.log; final 11/11
/tmp/am-native-notes.hWHcQa/obs.log, source-notes.png and scene-notes.png
inspected. Source menu/add/save/hover/click, scene menu/save/badge,
rename persistence, deletion removal. Existing context notes 24/24
/tmp/am-context-notes.bpmZ2y/obs.log; both isolated OBS exit0, two
unattributed shutdown allocations each. Full 44/44 CTest
/tmp/am-native-notes-ctest.log. Grid/narrow/inline rename behavior and
other themes not independently native-tested. Docs updated. Preserve
unrelated plugin.cpp comment; do not restart running production OBS.

## Menu bar Settings gear — 2026-11-25
Permanent rightmost palette-painted gear uses native action_Settings via
QToolButton::setDefaultAction, preserving action enabled state and native
Settings semantics. Existing native corner retained. Optional Action
Strip wraps the corner after its own items, reserves its width and
restores visibility/placement on disable. Safe-mode teardown destroys
strip before settings corner and restores native corner. No config
migration. 44/44 CTests including classic/compact, overflow, toggling,
native action enable state and restoration. Native OBS 32.2.0 Fluffy Dark:
3/3 checks, right edge 1198/1200, actual native Settings opened and
closed. Evidence /tmp/am-menu-settings.5n1jxt. Native OS menu bars
untouched. User OBS left running; no push.

## Full gradient dock headers — 2026-11-25
Existing titlebars preference is a two-pixel underline; added independent
titlebarFill boolean (default false), exposed as Gradient dock headers in
native Settings and Workspace. Full mode takes precedence if both enabled.
Reuse shared animation clock, palette/custom colors, pattern, period and
global Motion. Translucent 22% tint on native dock header, bounded cached
native-style ink mask with physical pixel AA guard; lower layer below
native child controls. No title replacement, floating/custom/vertical
excluded. Regression verifies native text pixels unchanged in styled Qt
fixture; 44/44 CTests including both settings paths. Native Fluffy Dark
OBS 32.2.0 full header probe 8/8: geometry, animated pixels, native
identity, reduced motion and removal. Evidence /tmp/am-title-gradient.bo1jTB.
Native pixel-perfect text preservation across all themes not established;
no user config preference automatically changed. No push.

## Hover-revealed dock overflow glyphs — 2026-11-25
User wanted cleaner dock headers with ellipsis only on hover. Paint-only
reveal for generic native dock More and specialized mixer More: reserve
geometry, retain native drag/menu/keyboard actions, and reveal on header
hover, button hover, keyboard focus, press, or open menu. Ordinary preset
overflow, source/channel menus and Settings gear unchanged. Track dock
HoverMove/Leave with WA_Hover and restore original attribute on teardown.
44/44 CTests. Native OBS 32.2.0 DarkHorizon at font 10/density -2: 16/16
checks across Sources and Audio Mixer using actual cursor movement,
stable title geometry, body concealment, menu open/close and keyboard
focus. Evidence /tmp/am-dock-hover.o4veOp; repeatable run-dock-hover.sh.
Other platforms and native custom-title docks not separately tested.
Existing unrelated src/plugin.cpp comment remains unstaged. No push.

## Mixer output loudness dots — 2026-11-25
Inspired by norihiro/obs-loudness-dock; independently implemented native
output-track tap using pinned unmodified libebur128 1.2.6 (MIT, bundled
queue BSD notice). Five footer indicators beside AudioBus on both faces,
exact hover readings, selected track 1–6, -23/-16/-14 LUFS reference,
reset/hide in mixer overflow and right-click menu. Defaults track 1 /
-14 reference, enabled only with the AudioBus wrapper. Bounded SPSC audio
blocks, worker measurement with histogram history, reset after dropped
audio, stale readings cleared, disconnect/join on teardown. Native mix
untouched. 45/45 CTests, isolated OBS 32.2.0 DarkHorizon seven native checks:
1 kHz stereo sine at .1 amplitude measured I=-20.101177 LUFS, TP=-20 dBTP;
track 2 silence, switching back, reset, disable, clean exit. Evidence
/tmp/am-mixer-loudness.0bA5QZ. Package stage verified binary and third-party
notices. Other platforms and surround layouts not runtime verified.
Existing unrelated plugin.cpp comment retained outside commit. No push.

## Native Settings polish — 2026-11-25
Restructured native Aftermarket page into six tabs (Appearance, Menus,
Mixer, Gradients, Panels, Action strip), compact native group boxes,
aligned forms with long-row wrapping, source picker under Panels, gain
options disabled when knobs off without losing values. Added static
palette preview using the actual mixer palette, Add color and Use theme
actions, and matching opaque-palette validation. No config migration;
native staged Apply/OK/Cancel retained. Existing Workspace unchanged.
RED six-tab separation; GREEN 45/45 CTests. Native OBS 32.2.0 isolated
Fluffy Dark and Catppuccin Latte Blue at font 10/density -2, 7/7 checks
each; all tabs fit at 1040x720 and 780x620 with no scrollbars, native
Apply persists custom palette. Inspected dark mixer/gradient and light
gradient screenshots. Evidence /tmp/am-settings-polish.TmZ5x0 and
/tmp/am-settings-polish.fpfhUp. Refreshed relevant docs screenshots.
Color picker uses native QColorDialog; selection interaction itself
not separately automated. Existing unrelated plugin.cpp comment untouched.

## Advanced Workspace polish — 2026-11-25
All seven existing tabs preserved. Scoped plain palette window surface
removes visually noisy background pattern only from the Workspace.
Menu-only options in Menus & widgets, Pick target in menu/mixer contexts,
Motion in menu/mixer/gradients, shared Apply/Reload only Mixer/Gradients.
Menu rule editor uses native appearance and placement groups with
scrollable technical details and persistent Save/Remove/Copy actions.
Mixer has grouped controls and a source filter preserving checked IDs,
including exact offline names; picking a mixer source clears stale search.
Shared palette-preview.h used by native Settings and Workspace; same
opaque color validation, first picked color paired with theme accent.
Panels and Action strip spacing/grouping; Dock layouts grouped saved,
management, recovery; Cue Deck has a split read-only numbered step list.
No configuration schema or saved behavior changes. RED/GREEN regressions,
46/46 CTests and 7/7 native checks each Fluffy Dark and Latte Blue at
820x590 and 640x480: no horizontal overflow, no scroll at default,
native menu capture, contextual toolbar/footer and draft palette reset.
Evidence /tmp/am-workspace-polish.vSnel1 and .46Vf1S. Inspected dark
screenshots. Later picked-source filter fix verified by full regression
suite. Four docs screenshots refreshed; older populated cue/layout/strip
screenshots retained as earlier examples. Unrelated plugin.cpp comment
left unstaged. No push.

## 2026-11-27 per-dock dimensions
Added shared native dock overflow actions Define dock dimensions and Unlock dock dimensions, including specialized mixer overflow. Width/height independent optional locks; unchecked axes use one-shot native resizeDocks; current size and content minimum displayed; persistent uniquely named dock settings; original min/max restored on unlock/unload. Panel collapse and dimension locking deliberately mutually exclusive. Native QWidget/layout hints, title/frame and original bounds used; independent content floor avoids Qt's self-referential fixed-size hint (growth/shrink regression). RED missing controller, GREEN 47/47 CTests including actual Qt resize, content growth/shrink, persisted reload, lock restoration, collapse and shared menu integration. Isolated OBS 32.2.0 real Scenes menu/dialog, content min 152×97, locked 320×220, splitter drag did not change width; Collapse disabled, Unlock removed saved preference; Mixer menu/dialog showed its different 196×54 minimum. Evidence build/dock-dimensions-smoke. Tabified/shared dimensions subject to Qt layout; floating/custom native title bars have no Aftermarket overflow; floating, light theme, conflicting tab locks and hosted platform runtime not separately qualified. Existing unrelated plugin.cpp comment and pycache not included.

Installation checkpoint: merged existing origin/main locally to preserve GPL-3.0-or-later packaging; final 47/47 CTests passed and staged binary matched the exact isolated runtime-tested binary. Atomically installed binary and notices/license, preserving previous production installation at /home/myrqyry/loam/obs-ui-augment/build/dock-dimensions-production-backup.DxuuAD. Production OBS not restarted. No push.

## 2026-11-27 organic gradient motion
Added Drift, Aurora, Tide and Bloom to the existing six pattern choices in both settings surfaces. Organic styles use 48 smoothly interpolated periodic samples, harmonic deformation and bounded palette blends, matching temporal/spatial endpoints, retaining native Qt painting, existing 30 Hz shared visibility-gated clock and audio reactivity. Duration range extended to 400–60000 ms; existing preferences preserved. Settings swatch samples the selected pattern (still, no extra timer). RED missing pattern helper, GREEN 47/47 CTests with all ten patterns, spatial/temporal loop checks, uniform palettes and persisted native settings. Native OBS Aurora underline and full-header probes each passed 8/8 checks, including motion-off and layer cleanup; evidence /tmp/am-title-gradient.Qlp8ET and /tmp/am-title-gradient.H0ppzY. Other organic styles exercised by Qt tests, not separately in OBS; streaming performance not benchmarked. Staged module atomically installed, previous binary backed up at /home/myrqyry/loam/obs-ui-augment/build/organic-gradient-backup.5Zg78v. No production OBS restart or push. Preserved unrelated plugin.cpp comment and pycache.

## 2026-11-27 spatial gradients
Added Orbit, Nebula, Vortex and Ripple as genuinely two-dimensional animated color fields. Normalized 96×48 fields use radial pools, independently moving mesh centers, spiral phase and radial waves, with smooth periodic time and bounded 64-entry GUI-thread texture cache. Shared clock timestamp enables non-reactive surfaces with matching palettes to reuse a field. Native text masks, rounded tracks, thumb protection and rotary values remain intact. Existing gradient choices, palettes, audio reactivity and motion toggle preserved. RED missing spatial helpers; GREEN 47/47 CTests, including variation along both axes, loop wrap, uniform palette, settings persistence, native text preservation and rotary integration. Native OBS Nebula full-header and Vortex underline each passed 8/8 checks (motion off and cleanup included), evidence /tmp/am-title-gradient.qJkR50 and /tmp/am-title-gradient.GhLh7b. Orbit/Ripple Qt-tested but not separately OBS-tested; streaming performance not benchmarked. Exact staged binary installed atomically; backup /home/myrqyry/loam/obs-ui-augment/build/spatial-gradient-backup.BFep1l. No production restart, preferences change or push. Unrelated plugin.cpp comment and pycache preserved.

## 2026-11-27 gradient size
Added 50–400% gradient size (default 100%) to native and workspace settings with still palette preview, validated persistent scale, scaled linear wavelength, normalized spatial field zoom and seamless cyclic ring harmonics. Existing settings and 100% rendering preserved. RED missing scale API; GREEN 47/47 CTests, including persistence, invalid bounds, changed actual rendered pixels for linear/spatial and rotary, cache separation and reduced motion. Native OBS full header Nebula 300% probe passed. Exact staged binary installed atomically; backup /home/myrqyry/loam/obs-ui-augment/build/gradient-scale-backup.kciTSN. No production restart or push. Unrelated plugin.cpp and pycache untouched. Streaming load not benchmarked.

## 2026-11-27 preserve mixer and AudioBus circles
User clarified native mute and monitoring circles, not just rotary gain/adjustment knobs. Recognized native channel buttons receive square theme-derived bounds using larger natural/explicit axis, original constraints restored on detach; no replacement of native icons or actions. Prior adjacent fixes retained: AudioBus 28px square outputs with 30px minimum row spacing and scrollable minimum canvas; circular hit geometry aligned with paint; gain/integrated meter bounds preserve original constraints across native theme/layout reapplication; shared centered square rotary painting. RED reproduced rectangular native buttons and restrictive fader maxima/short AudioBus; GREEN 47/47 CTests including detach restoration and actual rendered short canvas. Real OBS stacked mixer probe 11/11 passed (mute/monitor 27x27), Colorway Rose Pine side-by-side probe 19/19 passed (25x25), including narrow grid, alignment and unchanged audio values. Evidence /tmp/am-mixer-rotary.FteMKb and /tmp/am-mixer-columns.k89mus. AudioBus paint verified via Qt, not separately in native OBS runtime this pass. Installed staged binary atomically, backup /home/myrqyry/loam/obs-ui-augment/build/round-controls-backup.LpoqIy; no production restart or push. Unrelated plugin.cpp comment and pycache untouched.

## 2026-11-27 shared note interoperability
ContextNotes watches file and directory replacements with a debounced reload; native badges update on external writes, including Unscene. RED external-store notification test; GREEN 47/47 CTests. Actual OBS with both staged plugins loaded confirmed native and Unscene scene badges appear together after external write and disappear together after Unscene clears that note. Unrelated note retained. Exact tested module atomically installed; backup /home/myrqyry/loam/obs-ui-augment/build/shared-notes-backup.Lr3F1g. No production OBS restart or push. Unrelated plugin.cpp comment and pycache retained.

## 2026-11-27 conditional performance alerts
Default-on optional status-bar indicator; baseline/reset-aware rendering, encoding and primary stream drop counters; reconnects, congestion and sustained CPU/GPU/frame-budget pressure; six-poll recovery hold; current metrics and totals on hover/click. System CPU (Linux proc/stat, Windows GetSystemTimes) and GPU (optional NVIDIA NVML, Linux DRM gpu_busy_percent) queried on two-second worker with stale sample expiry, no external process or graphics context. Disabled/unload/safe-mode stops sampling. RED missing health policy/widget, GREEN final serial 48/48 CTests; prior overlapping test/build run had inspector executable temporarily unavailable, resolved by serial rerun. Native OBS probe first saw actual high CPU and render drops, so corrected assumption that inactive stream is necessarily healthy; final 5/5 passed with actual 94% system CPU, 29% NVIDIA GPU, 5 missed render frames, visible alert, settings toggle and persisted disable. Evidence /tmp/am-health-stats.eISQ4W. No intentional network interruption or resource stress; deterministic policy tests cover synthetic drops/reconnect/healthy recovery, no live stream fault test. Windows/macOS runtime and streaming overhead not benchmarked; missing system/GPU telemetry on unsupported platforms explicit. Installed exact staged module atomically; backup /home/myrqyry/loam/obs-ui-augment/build/health-stats-backup.DeNBIf. Production OBS not restarted, no push. Unrelated plugin.cpp comment and pycache retained.

## 2026-11-27 performance alert placement
Persistent three-way placement (status bar default, File/menu bar, both) in Appearance settings, applies live, shares existing policy and sampler. Reuse Settings corner immediately before gear; action strip wrapping/unwrapping and compact menu retain widget. Native system menu bar or missing corner falls back to bottom. RED missing placement API; GREEN 48/48 full CTests plus expanded focused coexistence test. Native OBS 8/8 checks passed: healthy hidden, actual metrics, top reparent, gear action retained, both, disable and INI placement=2. Native test healthy so active top rendering verified by Qt test, not live fault injection; other platforms and narrow menu bar runtime unverified. Exact staged binary installed atomically; backup /home/myrqyry/loam/obs-ui-augment/build/health-placement-backup.8PBiUX. Production OBS not restarted or pushed; unrelated plugin.cpp comment and pycache preserved. Evidence /tmp/am-health-stats.RcSJXO.

## 2026-11-27 less aggressive dock title elision
Reproduced exact-fit title losing characters due to redundant clearance reservation, with old nominal icon sizing potentially forcing elision. Measure actual overflow width + one 3px gap and font-specific icon spacer; complete title wins over both icon sizes. Geometry/style/font changes schedule refresh independently of rename; preserve native title action, end/middle mode, hover geometry and original state. RED exact-fit assertion; GREEN focused and 48/48 full CTests. Native OBS 32.2.0 Colorway probe 4/4: 140px elided, 650px full with icon, 323px exact full fit without icon, narrow again; visually inspected all three captures. Evidence /tmp/am-title-elision.bB1421. Scope dock headers; native mixer/source/property labels not changed in this pass. Exact staged binary installed atomically; backup /home/myrqyry/loam/obs-ui-augment/build/title-elision-backup.75SnZL. No production restart or push. Unrelated plugin.cpp comment and pycache preserved.

## 2026-11-27 Restart OBS shortcut
Added native frontend hotkey aftermarket.restart_obs (unbound by default), persisted bindings, Tools → Aftermarket → Restart OBS and existing hotkey action-strip integration. User confirmation; rejects known active OBS outputs and stream/record/replay transition states, modal and unsupported sandbox/package launches. Uses normal close, consumes restart intent only during accepted OBS EXIT; packaged standalone Qt Core helper waits for old PID to exit before starting original executable with startup-output/profile/collection/scene/minimize overrides removed. No force-close. RED missing request API, GREEN 49/49 CTests including real child wait/relaunch and cancelled request behavior, menu and installer tests. Native isolated OBS 32.2.0 confirmed registered menu/hotkey, cancelled prompt leaves first instance alive, hotkey confirmation actually restarts PID 156677 -> 156863, old PID gone and fresh OBS loads plugin. Evidence /tmp/am-restart.n673zb. Active-output refusal not exercised with actual streaming/recording, action strip uses existing native-hotkey path (not separately runtime-clicked), Windows/macOS/package CI not verified. Exact staged helper and module installed atomically, backup /home/myrqyry/loam/obs-ui-augment/build/restart-backup.iIO0he. Production OBS not restarted or pushed. Unrelated plugin.cpp comment and pycache retained.

## 2026-11-27 canvas-aware Quick Find
Kept popup (no dock). Public named canvas enumeration and all public sources; bounded recursive UUID/scene-item ID paths, distinct placement/root counts, dynamic kind/type/canvas facets, unplaced candidate scope, concise rows and usage tooltips/context menu, safe main-frontend jump validation, optional Unscene reveal v1. Shared existing collector/ranking with Command Center. Global source/filter/canvas and per-scene item signals increment a thread-safe generation; visible Quick Find coalesces changes, disconnects while hidden, closes on collection changes. No arbitrary default jump for shared sources. RED missing scope/placement APIs; GREEN 49/49 CTests incl real secondary canvas, duplicate placement paths, stale validation and signal mutation. Cross-plugin isolated OBS 32.2.0 native 13/13 checks: popup, canvas/type/scope filtering, rename while open, result count, reveal without program change, hierarchy and attached-filter search. Evidence /tmp/am-search-upgrade.pinoqX. Secondary-canvas scene switching, nested-scene reveal routes, live Command Center facets/refresh, actual Atrium-specific canvas behavior, other platforms and large-collection performance not qualified; no unsafe automatic deletion. Exact staged plugin installed, backup /home/myrqyry/loam/obs-ui-augment/build/search-upgrade-backup.bjmUyR. No production restart or push; preserve unrelated plugin.cpp comment and pycache; remote CI commits still need reconciliation before publishing.
## Shared CI verified SDK-only cache

Opt in to shared workflow/engine 73cc0ec, retaining the unchanged specialized Linux verifier and all eight matrix rows. Local clean OBS 32.2.0 cache-miss pilot built the plugin and all 48 registered native CTests passed; exact staged/extracted module and both license files verified, archive SHA-256 checked and native ELF exports inspected. Restoring only the installed SDK and receipt at the same prefix passed the actual SDK-only verifier with the same receipt and no SDK compile or source fetch. Hosted cache hit, OBS33 cache-specific build and Windows/macOS jobs still require hosted qualification; no runtime UI changes or local installation.

## 2026-11-27 local feature reconciliation
Combined all three outstanding feature commits and the pre-existing comment
correction with current remote main, retaining the 73cc0ec shared workflow,
SDK-only cache, and 49-test floor. Restart helper packaging had been
missing from the exact allowlist; six Windows/macOS layout fixtures
reproduced the rejection, now pass with missing helper/license and extra
file rejection. Linux verifies the adjacent executable, dependency
resolution, no embedded runtime search paths, archive execute mode and
byte-identical extraction. Full existing local suite 49/49; independent
clean Release build using the pinned OBS32 SDK passed 49/49, with no
skips/failures, and the four-file archive was inspected and checksum
verified. Shared driver source matches the pinned revision. Hosted OBS33
and Windows/macOS runtime verification remains outstanding. No production
installation or OBS restart during this reconciliation.

## Hosted follow-up to 47b181d
Run 46110039221: plan, four engine builds, both Windows, both Apple
Silicon and Linux OBS32 passed. Intel macOS both compiled, failed bundle
signing because the nested restart helper was unsigned. Explicit helper
architecture, linkage and ad-hoc signing/verification before enclosing
bundle signing; fixture and command-order tests pass. Linux OBS33 restored
an exact cache key, but receipt rejected its contents; exact cause of
original mismatch unavailable from old diagnostics. Updated shared workflow
pin for quarantine/rebuild, pre-caller save and detailed receipt diagnostics.
Real local OBS32 cache rejection recovery and tar roundtrip passed in
shared engine; local OBS33 source configure blocked by FFmpeg 6.1 vs 8.0.
No user runtime/system package changes. New hosted matrix pending.

## 2026-11-28 earlier property columns and subtle row dividers
Local checkpoint 2027c32 reduces usable-width targets from 680/1020 to 560/840 logical pixels; native per-row fit constraints remain. Added 1px theme-aware hairlines at 12% WindowText alpha between visual rows of compact multi-column blocks only, without extra grid columns or added padding. Divider widgets are input-transparent, removed before native row restoration, hidden with collapsed sections, and repainted on palette/style changes. RED missing dividers; initial reflow crash traced to stale allWidgets snapshot, fixed by guarded form-owner snapshot; GREEN 49/49 CTests including rendered palette change, width transitions, section collapse, value preservation and teardown. Native OBS 32.2.0 Colorway Rose Pine Love and Dawn Pine each 10/10, plus staged binary 10/10. Verified real 650px dialog / 606px section reflow; inspected dark/light captures. Evidence /tmp/am-section-layout.t3bMBR, /tmp/am-section-layout.3SQkiA, /tmp/am-section-layout.Q0C5zr; copies in Pictures/OBS-Colorway-20261128-191025/images. Exact staged binary atomically installed; backup /home/myrqyry/loam/obs-ui-augment/build/property-divider-backup.8834y6. Restart helper unchanged. Production OBS not restarted, no push; unrelated pycache preserved. Other platforms not verified.

## 2026-11-28 stable Settings cog during health alert transitions
RED: immediate gear position changed while the health warning cleared, before Qt's queued menu-bar layout settled. Synchronize inner/outer corner layouts, resize and preserve the corner's right edge in the same update. GREEN: deterministic health samples verify unchanged gear x before and after event processing for alert recovery, reappearance, reason-count text changes, Both placement and wrapped Action Strip with hamburger mode. 49/49 CTests; focused real XCB test passed. Exact staged module loaded in isolated OBS 32.2.0, 8/8 existing native health checks passed (actual sample healthy; no live fault induced). Installed exact staged binary atomically; backup /home/myrqyry/loam/obs-ui-augment/build/health-anchor-backup.VZiW1A. No production restart or push; other platforms untested.

## 2026-11-28 Colorway Soft Touch rotary material
Opt-in via resolved QSS marker colorway-soft-touch-v1, ordinary themes unchanged. Shared rotary painter uses palette-relative directional rim and two diffuse radial face gradients, inverted during slider-down; surface is predominantly Window color for matte same-tone relief. Gain, balance and sync encoders preserve rings and input/value geometry. No extra widgets, effects, offscreen buffers or timers. RED reproduced absent material change; GREEN 49/49 CTests, including actual pressed/restored raster and theme reversal at constant value/geometry. Exact staged module 12/12 native OBS mixer checks each in Rose Pine Love and Dawn Pine Soft Touch. Native screenshots copied into existing Pictures capture folder. Installed exact staged module atomically, backup /home/myrqyry/loam/obs-ui-augment/build/soft-touch-backup.DyPwln. No production restart or push; other platforms untested. True external blurred shadows, illuminated status controls, other plugin painters and spring animation remain outside this increment.

- Soft Touch follow-up: shared rounded material faces for owned dock-header and text toggle controls with recessed checked/pressed state and diffused palette accent illumination. Existing interaction animation clock and reduced-motion behavior retained; no added widgets or timers. RED raster unchanged; GREEN motion test and 49/49 CTests, native dock hover 17/17 each in Rose Pine Love and Dawn Pine Soft Touch. The empty-mixer specialized overflow was hidden with both baseline and new module; material probe now checks actual visible generic fallback when appropriate (original default probe unchanged). Captures saved in Pictures/OBS-Colorway-20261128-191025/images. Outer blurred shadows and broader custom widget material coverage remain pending.

- Responsive filter columns: inspected user's open LLL Sound STT filter in Adapta Evergreen, with actual ~1077px property pane and one-column rows. Fixed static 268px eligibility ceiling by measuring actual cell widths and choosing the widest useful packing, favoring two columns if three excludes more rows. Retains full-width paths and oversized labels, uses conservative 16px resize buckets, preserves native controls. RED realistic Qt fixture rejected device/caption pairing; GREEN 49/49 CTests and actual OBS 32.2 native filter fixture 4/4 checks, 10/10 native group checks on staged combined module. Screenshot /home/myrqyry/Pictures/OBS-Colorway-20261128-191025/images/aftermarket-adaptive-filter-columns.png; actual user's LLL filter not modified or exercised by the probe. Exact staged module atomically installed, including prior Soft Touch updates; backup /home/myrqyry/loam/obs-ui-augment/build/property-fit-backup.UAv7vu. No normal profile edits, restart or push. Other platforms unverified.

- Dock tabs in titlebar: native QMainWindow tab strips move to North for recognized horizontal tabified groups, redundant title row replaced by owned zero-height placeholder only while grouped. Native tabData matched as opaque ID against known live dock objects, never dereferenced. Preserve full names, native tab selection/order, original dock features, context options (including Mixer options entry), and restore original title widget/area position when floating, ungrouped, disabled, or torn down. Right-click tab or ordinary grouped dock overflow toggles persisted preference (default on). Unsupported/custom titles and vertical tab layouts retain native title treatment; Qt tab position is area-wide. RED reproduced bottom tab strip; GREEN 49/49 CTests, 11/11 staged OBS 32.2 checks each in Adapta Evergreen and Rose Pine Dawn Pine including real Scenes/Sources tabification, click switching, programmatic reordering, float/retabify and native close policy. Actual mouse drag-out and other platforms not independently verified. Screenshots of actual native tabs saved in /home/myrqyry/Pictures/OBS-Colorway-20261128-191025/images, evidence /tmp/am-tab-title.8mrTK2 and /tmp/am-tab-title.90arFY. Staged binary atomically installed, previous backed up at /home/myrqyry/loam/obs-ui-augment/build/title-tabs-backup.nVdzfT. No production OBS restart or push.

- Action strip crash 2026-11-28 23:02 CST: systemd core PID 2632554 SIGABRT shows invalid free in Qt QObjectPrivate::deleteChildren / QToolButton destructor / Aftermarket context-menu callback on main thread. Stack QMenu parented to shortcut button was destroyed by synchronous rebuild during rename. Separate earlier streaming-media timestamp warning is not the abort stack. RED actual context-menu Rename via QInputDialog reproduced double free in action-strip test, GREEN stable window parent and queued rename/move/remove/editor after context menu unwinds, 49/49 CTests on crash-only module. Installed exact staged binary with backup /home/myrqyry/loam/obs-ui-augment/build/action-rename-backup.WrTFl1. Mixer footer changes intentionally excluded and preserved as working diff /tmp/am-mixer-footer-pending.patch plus native probe. No push or restart. Other platforms unverified.

- Mixer footer consolidation: single AudioBus footer with native layout and Advanced Audio Properties action proxies, loudness indicators, no old Options pill or hidden count row. Specialized title overflow also available through generic header fallback; floating docks use the same-row fallback. Native Options menu must be resolved on each opening because OBS can replace it; open its existing QWidgetAction popup after the overflow closes instead of sharing its menuAction. RED native checks demonstrated missing menu and delayed floating fallback; GREEN 49/49 CTests and 9/9 staged native OBS 32.2 checks in Adapta Evergreen with three real fixture audio sources, native layout click, Advanced Audio Properties dialog, actual native options popup, and float fallback. Exact staged module installed atomically; backup /home/myrqyry/loam/obs-ui-augment/build/mixer-footer-backup.wDa1U5. Screenshots /home/myrqyry/Pictures/OBS-Colorway-20261128-191025/images/aftermarket-single-row-mixer.png and aftermarket-single-row-mixer-footer.png. Earlier Action Strip rename fix included unchanged. No production OBS restart or push. Other platforms/localized toolbar labels unverified; live user's mixer not altered. Streaming Media timestamp issue remains separate.

- Titlebar tab style parity: native tab bars marked only while recognized as titlebar replacements. Their scoped typography follows the active dock's font and resolved native title selector, re-evaluated on theme/font changes with cached source styles, restoring prior bar stylesheet on disable/ungroup. GradientController shares regular title header accent/fill options and animation clock; cached native label coverage protects text and icons, static state changes invalidate the mask. Native selected/inactive tab styling and interactions remain intact. RED both focused tests failed for missing font inheritance and gradient target; GREEN 49/49 CTests, 16/16 native OBS32 checks each in Adapta Evergreen full fill and Rose Pine Dawn Pine accent mode including 12pt bold font parity, animation, selection/reordering, float/retabify. Final screenshots /home/myrqyry/Pictures/OBS-Colorway-20261128-191025/images/aftermarket-title-tabs-style-{dark,light}.png. Exact staged binary installed atomically, backup /home/myrqyry/loam/obs-ui-augment/build/tab-style-backup.YmrdRs. No production restart or push. Custom titlebars and other platforms unverified; ordinary tab widgets unaffected. Unrelated untracked .github/scripts/__pycache__ left untouched.

- Titlebar tab glyph parity: shared ordinary TitleGlyph renderer produces cached native QIcons (14px, palette-based ink, 1x/2x/current DPR, no custom icon engine) for tabified docks, including the existing Colorway plugin registry and built-in fallback symbols. Preserve existing native icons, track by dock identity, restore original tab icon and size on disabling/ungrouping. RED native tab icons absent in focused regression; GREEN 49/49 CTests including palette recoloring, stable icon key, reorder, disable and gradient pixel protection with an icon; staged module passed 18/18 native OBS checks each in Evergreen full gradient and Dawn Pine accent mode. Actual Scenes/Sources screenshots /home/myrqyry/Pictures/OBS-Colorway-20261128-191025/images/aftermarket-title-tabs-icons-{dark,light}.png. Staged binary atomically installed, backup /home/myrqyry/loam/obs-ui-augment/build/tab-glyph-backup.Xw9Gwe. No restart or push. Other platforms unverified. Unrelated untracked pycache untouched.

- Titlebar tab hover overflow: reuse DockHeaderButton hover-only painting and native QTabBar right-side button slots, permanently reserve space so text/icons and tab geometry do not move on hover. Each menu targets its own dock without selecting the tab, reuses the original owned dock menu (including specialized mixer options link), and follows native reordering. Existing occupied native right-side buttons left intact; context menu remains available. Cleanup on ungroup/disable; no replacement tab system. RED missing buttons; GREEN 49/49 CTests plus 25/25 native OBS checks each in Evergreen full-gradient and Dawn Pine accent modes, actual pointer hover/reveal/conceal, inactive menu click, unchanged geometry and float/reorder checks. Exact staged binary atomically installed; backup /home/myrqyry/loam/obs-ui-augment/build/tab-hover-backup.nku0Cx. Captures /home/myrqyry/Pictures/OBS-Colorway-20261128-191025/images/aftermarket-tab-hover-overflow-{dark,light}.png. No production restart or push; other platforms not verified. Meristem service unavailable on two attempts; used current repo and installed TDD skill. Unrelated untracked pycache untouched.

- Soft Touch/Neumorphic contact relief: raised custom faces paint three bounded fading directional shoulders; depressed faces have none. Shared rotary painter draws these beneath the existing value arc, retaining the native gain/pan/sync interaction and ordinary-theme rendering. No additional timers, image buffers or effect widgets. RED pixel regression missing exterior shoulder; GREEN 49/49 CTests including light/dark 1x/2x raster bounds and existing motion/knob state tests. Native OBS Neumorphic mixer 12/12 checks each in Rose Pine Love and Dawn Pine (runner accepts separate material OBT); before/after captures inspected. A separate native hover test reports mixerDock_open_menu_reveals=0 on both prior installed module and staged candidate (16/17 each). Likely generic overflow switches QMenu without rebinding hover-reveal signals; not addressed in this focused material commit. Evidence /tmp/am-contact-{before,dark,light,hover,hover-baseline}.log, captures /home/myrqyry/Pictures/OBS-Colorway-20261128-191025/images/aftermarket-neumorphic-relief-{dark,light}.png. Staged binary atomically installed; backup /home/myrqyry/loam/obs-ui-augment/build/contact-shoulder-backup.7FMFMF. No push or production restart. Other platforms and frame-time impact unmeasured; light-theme capture suggests rotary face palette selection deserves a separate review.

- Neumorphic surface palette correction and overflow menu lifetime: native RED probe showed VolumeSlider Window/Button/Base alpha 0 (transparent black), sampled face #030303 against light panel #faf4ed. Shared custom material painter now resolves opaque backing palette roles from widget ancestry, preserving ink/accent and ordinary theme rendering; gain, pan/sync, inactive meter zones, header and toggle material use it. Opaque black is preserved rather than treated as missing. Generic dock overflow now rebinds its reveal signals whenever mixer menu alias changes, disconnecting old menu and clearing state on destruction. RED menu regression and native prior hover failure; GREEN 49/49 CTests (including controlled signal rebinding test, avoiding platform popup focus ambiguity), 13/13 real mixer checks each in Neumorphic Rose Pine Love/Dawn Pine, face #1c1a29/#f4eee6, 17/17 real hover checks including mixer popup reveal. Light screenshot inspected. Exact staged module installed atomically; backup /home/myrqyry/loam/obs-ui-augment/build/material-palette-backup.3dB8iL. Evidence /tmp/am-palette-{native-red,dark,light,hover,final-suite}.log; captures /home/myrqyry/Pictures/OBS-Colorway-20261128-191025/images/aftermarket-neumorphic-palette-{dark,light}.png. No push or production restart; non-Linux runtime and frame-time impact remain unmeasured. Unrelated pycache untouched.

- Titlebar tabs now display title text only on the active dock, keeping the themed icon and reserved hover overflow slot on each inactive tab. First approach mutating tabText failed on native Qt layout/reorder (Qt repopulates dock titles); replaced with scoped native QSS selected-state sizing and transparent inactive text, preserving native tab data, full real titles, and accessibility. Full tooltip maintained per dock; restored when titlebar tabs disabled. RED regression on inactive width/title; GREEN 49/49 CTests including pixel comparison on inactive rename, expansion on activation, tooltip updates, restoration, and 29/29 actual OBS checks each in Adapta Evergreen and Rose Pine Dawn. Screenshots visually inspected. Evidence /tmp/am-active-tabs-{suite,dark,light}.log; captures /home/myrqyry/Pictures/OBS-Colorway-20261128-191025/images/aftermarket-active-tab-title-{dark,light}.png. Exact staged module installed atomically; backup /home/myrqyry/loam/obs-ui-augment/build/active-tab-title-backup.tiF997. No push or production restart. Other platforms and arbitrary third-party styles not visually qualified. Unrelated pycache untouched.

- Material shape pass: shared clamped logical-pixel radius helper (8px controls, 9px patchbay nodes), use same silhouette for custom header and text toggles in all states, clamp tactile relief and buried light. Native titlebar tabs get 8px radius, full gradient coverage follows individual rounded tab shapes with a one-pixel guard rather than tinting the rectangular strip. RED pixel comparison caught squared corners, intermediate mask tinted antialiased white corner pixels, corrected with inset. GREEN 49/49 CTests, 29/29 real OBS tab checks each in Evergreen and Dawn Pine, native captures inspected. Evidence /tmp/am-shapes-{final-suite,native-dark,native-light}.log; screenshots /home/myrqyry/Pictures/OBS-Colorway-20261128-191025/images/aftermarket-rounded-tabs-{dark,light}.png. Staged binary atomically installed, backup /home/myrqyry/loam/obs-ui-augment/build/material-shape-backup.OFffw8. No restart or push. Native accent bar, other custom widgets and Timeline-specific painter coverage remain separate; other platforms unverified.

- Property section toggle circular face: RED hostile theme minimum height made control taller than 20px; native rounded QSS alone did not render a reliable face. Scoped density/inset override and circular shared material painter with state arrow and keyboard focus ring, no new timers or layout changes. GREEN 49/49 CTests and 12/12 native property checks including 20x20 expanded/collapsed geometry and responsive layout. Evidence /tmp/am-section-round-native-final.log. Installed staged binary, backup /home/myrqyry/loam/obs-ui-augment/build/round-section-backup.12HaFY. No restart/push. Other platforms untested.

- Mixer footer theme fix: native layout and advanced-audio proxy controls preserve original OBS dynamic theme classes; update on class changes from original button/action, without replacing action identity. RED missing proxy theme class, GREEN 49/49 CTests and 10/10 native footer checks in Macchiato Rosewater Neumorphic including native icon-class parity and actual action invocations. Evidence /tmp/am-mixer-icon-{suite,native}.log, screenshot /home/myrqyry/Pictures/OBS-Colorway-20261128-191025/images/aftermarket-mixer-themed-icons.png. Exact staged binary installed; backup /home/myrqyry/loam/obs-ui-augment/build/mixer-theme-backup.dFFxWv. No production restart/push; other platforms not verified.

- AudioBus responsive node spacing: replace 240/310px fixed canvas minimum with 126/154px geometry-derived floors, compress gap then source/device label widths, retain 28px circular output hit targets and vertical scroll. Wire drawing and hit testing share responsive port coordinates. Hover fill, outline, port and cable emphasis preserve selection/activity semantics; pointer feedback and 132ms motion respect the cached global motion setting and Qt animation hint, timer stops on settle/hide. RED narrow viewport horizontal-scroll regression; GREEN 49/49 CTests including 185px device fixture, hover pixels, click routing and timer lifetime; 10/10 actual OBS flip/graph checks in Macchiato Rosewater. Native dock constrained by stock mixer to 283px (273px canvas); narrower width verified in standalone widget only. Existing native shutdown reports 2 leaks, also present in prior flip runs; not investigated here. Evidence /tmp/am-bus-{suite,native}.log, captures /home/myrqyry/Pictures/OBS-Colorway-20261128-191025/images/aftermarket-audiobus-{responsive,hover}.png. Installed exact staged module; backup /home/myrqyry/loam/obs-ui-augment/build/audiobus-responsive-backup.Lczeie. No push/restart. Extremely narrow widths below geometry floor still scroll horizontally, other platforms untested.

- Circular geometry invariant: AudioBus output hover stroke thickens inward rather than extending outer diameter into adjacent compact rows; retain existing 28px circular hit target. Mixer square-size enforcement recognizes btn-mute/btn-monitor theme classes independent of localized tooltip text. Both RED regressions reproduced; GREEN 49/49 CTests and 13/13 native Macchiato Rosewater rotary checks, all observed mute/monitor controls 25x25. Evidence /tmp/am-circles-{red,green,suite,native}.log. Exact staged module installed; backup /home/myrqyry/loam/obs-ui-augment/build/circular-geometry-backup.toIB5Q. No production restart or push; other platforms and non-mixer circular controls not audited. Dock flip intentionally retains perspective animation; no change to that effect.

## 2026-11-30 Native source action discovery
Command Center now discovers versioned, bounded, parameter-free source
actions from optional plugins through libobs procs. Local GUI confirmation,
transient tokens, weak source identity, current collection and live manifest
revalidation; no shell or remote execution endpoint. Refusals are shown.
RED missing catalog; GREEN 51/51 CTests including actual libobs fixture
coverage for malformed/duplicate manifests, stale tokens, changed collections,
private/removed sources and refused actions. Exact staged Aftermarket and
Streaming Media modules in disposable full OBS passed 9/9 native checks:
cancel leaves settings unchanged, select video/audio independently, enable and
disable auto-advance. Initial probe reused one obs_data object for both
sources; corrected fixture uses separate settings and allows tick dispatch.
Evidence /tmp/am-source-actions.THkYiI/obs.log. No installation or push.
Protocol docs in Streaming Media docs/architecture.md. Timeline persistence,
parameter schemas, completion/event telemetry and other providers remain open.

## 2026-11-30 — Optional Streaming Media playback health consumer

Aftermarket health sampling now collects only enabled, public, active Streaming
Media/Audio sources, with held refs and no proc calls under enumeration lock.
Recognizes fresh (0–2000 ms) clock_stalled, recovering and error phases;
missing, malformed, unknown, stale, paused and unverified live samples do not
trigger an alert. Cap 128 eligible sources. Warning is separate from network
and output lag, clears immediately when no confirmed issue remains, and
reuses existing command-field/status/menu surfaces. No new dock, stream
control or dependency. RED missing interface and sample member, GREEN full
build and 52/52 CTests including real libobs provider fixture and Qt widget
checks. Isolated full OBS with actual Streaming Media module: 7/7 native
checks (locally rejected URL; inactive ignored, active warning, separate
reason, hide clears, show restores, stop clears), exit 0. First harness run
had all seven checks pass but expected six; corrected and reran successfully.
Evidence /tmp/am-media-health.Q1xS5y/obs.log. No induced network outage,
cross-platform qualification, live installation or push. Unscene row and
preview-selection changes already in progress in its separate working tree;
left intact. Next: source-row integration after that work is reconciled,
then opt-in failover controller and fault-injected recovery telemetry.

Startup-stall telemetry compatibility: recognize startup_stalled in optional
fresh Streaming Media v1 source health, under the existing separate media
warning category. RED fixture rejected missing phase; GREEN 52/52 CTests.
Paired actual Streaming Media/Aftermarket module native regression 7/7,
exit 0. Startup phase covered by deterministic real-libobs provider fixture;
native test exercises existing error/visibility/stop path.
Evidence /tmp/am-media-health.buy1hH/obs.log.

Lobster-inspired native property discovery (2026-11-30): command center
search results now expose a read-only declared OBS schema via Shift+Enter
or the Inspect property keys button. Exact UUID/type and filter ownership
are revalidated; collection change invalidates pending inspection and closes
dialogs. Bounded recursion/output, scalar readback only, no text/path/compound
values. RED missing API, GREEN 52/52 CTests. Native isolated OBS 32.2.0
20/20 checks, exit 0, including actual Color Source width 320 readback.
Earlier native probes failed because fixed wall-clock cleanup raced queued
dispatch; corrected probe waits for observed removal/dialog state with a
bounded timeout. Evidence /tmp/am-command-native.9fVrNH/obs.log and
/tmp/lobster-aftermarket-final-suite.log. No live installation or push.

Attached filter source actions (2026-11-30): discover through public input/
scene parents, accept private attached OBS filters only within that scope,
retain weak parent + filter, revalidate attachment before invoking provider.
Path labels identify parent / filter, no provider calls under filter-list
lock. RED missing attached filter, GREEN 52/52 CTests. Actual production
HyperDSP provider + command catalog and Timeline action consumer verified
real audio, rename, detach, and serialized source recreation; transient
catalog token refused after recreation. No new full desktop UI probe or
cross-platform qualification in this pass.

- Aitum-inspired production monitor and workspace switching (2026-11-30,
  cdfe15d): one bounded read-only output inventory, canvas/encoder mapping,
  elapsed-time-normalized throughput, dropped frame deltas and history;
  Command Center opens monitor and restores/undoes existing named layouts.
  GREEN 53/53 CTests, production Linux module built. No live-output monitor
  or full desktop UI qualification yet. Remaining: per-encoder render/encode
  timing and shared production telemetry; adaptive panel layouts and preview
  guides. Do not start outputs or replace the workspace manager.

- Native plugin diagnostics dashboard (2026-12-03): replaces the text
  report with a modeless per-instance table, separate device VRAM and
  Renderloom budget summaries, lifetime counters and weak-source-keyed
  refresh deltas. Manual default; live refresh only while visible.
  Reuses cells, handles counter reset/unavailability/disabled/recreated
  sources, copies report on demand, closes on collection switch or safe
  mode. 57/57 CTests; native isolated OBS 11/11 checks, clean exit,
  actual Renderloom + Sight counter fixture, no libobs leaks reported.
  Evidence /tmp/am-diagnostics-dashboard.4Q2hxO; real Renderloom cache
  test /tmp/am-dashboard-renderloom.log. No active installation or push.
  Follow-up: simultaneous production telemetry qualified via
  tests/native/run-diagnostics-production.sh and its native probe.
  Aftermarket 53ab6f8, Renderloom d4a0244, Sight 320e4c8,
  HyperShaderFX b9b43d9 (ONNX-only, no Qt dock), EmuLensFX 45f822b.
  Four face-image sources, independent filters, optical mode 17→18.
  10/10 native checks, 478 Sight landmarks, real nonzero producer
  counters and dashboard deltas, 1 MiB Renderloom cache, clean OBS
  exit and zero reported libobs leaks. Evidence:
  /tmp/am-diagnostics-production.RZUVi1/obs.log and
  production-dashboard.png. Initial fixture symlink rejection was
  corrected by copying the shader into its isolated data root, not
  by weakening the shader-path guard. Software OpenGL only.
  Remaining: per-plugin logical allocation accounting beyond
  Renderloom, streaming overhead and cross-platform measurement.
  No global GPU budget or automatic throttling implemented.

- EmuLensFX logical texture accounting: optional atomic
  mqr_texture_memory_v1 owned_color_bytes snapshot, displayed as a
  gauge in Aftermarket. Counts actual owned color texture payload;
  not driver VRAM, other GPU resources or transient allocations.
  Native optics SDR/HDR/feedback/Bloom and release checks passed
  (55 tests + one optional skip). Aftermarket 57/57; simultaneous
  production probe 11/11 with 2162688 bytes displayed as 2.1 MiB,
  zero reported libobs leaks. Evidence:
  /tmp/am-diagnostics-production.FCM1EY/obs.log.
  Remaining: extend accounting to Sight and HyperShaderFX;
  qualify physical GPU/streaming overhead and cross-platform
  behavior. No active install or push.

## 2026-12-06 — Shared OBS MIDI control
- Add Tools → Aftermarket → MIDI Control: explicit one-controller ALSA subscription, unique name-pair discovery/reconnection, note/CC MIDI Learn for native registered hotkeys, native logarithmic mixer volume and mute; unmapped channel-voice routing to one existing HyperDSP MIDI instrument. Source UUID/registered-hotkey identity validated on dispatch. Per-collection bounded atomic JSON; default disabled; duplicate controls rejected, learning consumes queued and triggering events; disconnect/disable/overflow/collection switch/emergency suspend resets edge state and requests panic. Linux ALSA required, other platforms report unavailable. No changes to HyperDSP or existing user profile.
- RED missing mapping API; GREEN core persistence, malformed input, edge, and actual menu tests. Full rebuilt CTest 58/58, native isolated OBS with actual installed HyperDSP chip engine and real ALSA virtual sender 28/28 plus persisted mapping check. First native probe incorrectly began the next Learn while previous button messages were queued, causing three failures; separated event steps and additionally drain pending messages on Learn. Verified native mixer volume/mute/hotkey, generated audio, reconnect, emergency panic and resume. OBS exit 0, 2 remaining allocations reported (not leak-free qualification, cause not established). Evidence /tmp/am-midi-all.log, /tmp/am-midi-all.xml, /tmp/am-midi-native.LY3hgb/obs.log and /tmp/am-midi-native-safety.log. Staged package and dependency check; no live installation or push.
- Follow-up: multiple controller/instrument routes, declared filter scalar/property controls and advertised source actions, soft takeover/relative encoders, feedback, right-click learning, Windows/macOS, physical MIDI controller and actual scene-switch integration probe. Absolute volume jumps and GUI-timer MIDI latency are explicit limitations.

## 2026-12-06 — Native portable avatar actions
- Sight exposes loaded Greet/Bow/Cheer/Dance through the existing
  source-action contract and source-scoped hotkeys. No new Aftermarket
  runtime feature or dependency needed: the command catalog, Action
  Strip and MIDI Learn already consume these interfaces. Timeline
  already supports persisted source UUID/type/action bindings.
- New isolated production-consumer probe
  `tests/native/run-avatar-actions.sh SIGHT_REPO GENERATED_MODEL OLD_MODEL`
  links real Action Strip/NativeActionBridge, SourceActionCatalog and
  Timeline's production source-action header against actual Sight module.
  RTX 2070 SUPER 21/21 checks: two distinct sources, inert discovery,
  wrong collection, actual rendered motions, neutral release, rename
  retaining UUID hotkey, serialized Timeline binding, hidden rejection,
  model replacement by older TML and removed source rejection. First
  run caught asynchronous OBS source update assumption; wait now requires
  different visible model frame and matching new catalog. No live
  desktop UI, physical MIDI or Timeline scheduler qualification.
  Evidence on Windows volume
  loam-external/psd2live-qualification/articulation-repair/
  avatar-actions-integration-final.log.

## 2026-12-06 — Cue Deck ownership / Soma navigation
- Cue Deck remains the sequence authoring, waits, layouts, hotkeys and playback owner. New native Tools → Aftermarket → Cue Deck action selects the existing workspace tab; no cue starts. The stable action object name aftermarket-tools-cue-deck is the optional UI-only handoff for Soma, disabled outside active frontend state.
- Focused menu/inspector/cue tests 4/4 and isolated native workspace probe 8/8 passed. Evidence /tmp/am-cue-nav-test.log and /tmp/am-workspace-polish.SkO34K/obs.log. No live install/push. No new sequence engine or saved data format.
- Future: expose typed Soma desired-state actions to Cue Deck through an explicitly authorized, validated adapter, preserving Soma review/readback and separating dispatch from confirmed effects. No automatic migration or execution.

## 2026-12-06 — Typed Soma recipe steps in the existing Cue Deck
- Atomic single-write named cue creation including frozen typed recipe steps; preview shows exact collection/operations/values. Optional versioned Synapse Qt action endpoints, no extra engine, no model during playback, missing provider fail closed. Manual Run/Action Strip only; rhythm triggers refuse typed cues. Fresh Soma validation/readback, stop on failure without rollback; dispatch-only hotkeys remain distinct. Legacy cue shape preserved; new step type requires upgraded Aftermarket.
- RED missing cue type/atomic create API; GREEN cue-deck regression (provider unavailable, automatic playback refusal, failed readback halts subsequent hotkey, successful replay, reload), all 59/59 CTests and actual combined OBS fixture: save pending Soma proposal only in Aftermarket, stale rename rejection, stop model and real scene/item readback. Evidence /tmp/am-typed-cue-full.log and /tmp/soma-assistant-host.1k2qqK/host.log. Action Strip routes manual run but wasn't separately clicked in combined fixture; no actual rhythm trigger integration for typed rejection beyond core test. No live install/push.

## 2026-12-07 — Native Settings navigation from Workspace (FP-04 partial)

Preserve existing global preferences and specialized editors; add contextual
OBS Settings button on Menus & widgets, Mixer, Gradients, Panels and Action
strip. Uses original OBS action and selects real Aftermarket category,
including existing dialog reuse and modal creation. Unknown categories
refuse; pending request cleared after action. Native Settings hints at
Workspace tools. Clean mixer/gradient controls reload on return, dirty
draft retains existing optimistic-concurrency baseline. Motion, compact
menus and tooltip controls refresh; other duplicated immediate controls
still need comprehensive synchronization/ownership reconciliation.
RED missing navigation interfaces; GREEN both widget regressions.
Isolated native OBS workspace probe 10/10, including Gradients link,
Cancel preserving unapplied draft, layout at 820x590 and 640x480,
and existing cue/rule workflows. Evidence /tmp/am-workspace-polish.cwITgo/obs.log.
Rebuilt complete local suite: 58/59 initially; quick-find-obs segfault
during libobs teardown, isolated rerun passed. Cause unverified; do not
claim clean full suite. Concurrent diagnostics work advanced HEAD to
4ac516f; only navigation files included in this checkpoint. No live
installation, restart, or push. Full ownership de-duplication and
cross-surface sync remain open. See docs/user-guide.md.

## 2026-12-07 — Preview transform fallback guidance (FP-06)

Native preview scaling mode must be fitted as well as matching the
reported percentage. Fixed/manual zoom can otherwise collide with
the truncated fitted percentage and display incorrect decorations
after pan. Check the actual OBS scaling combo and preview lock/
enable state, fail closed on unavailable controls, and hide only the
decorative layer. Compact theme-native label beside scaling control
explains Native handles / Preview inactive, with accessible tooltip
and Scale to Window guidance. Label is removed on opt-out; no zoom,
scene transform, native mouse routing, color ownership or render
callback changes. Clear/hide the visual if no scene is available.

RED isolated OBS probe failed five status/eligibility checks.
GREEN actual isolated OBS 6/6, including fitted selection, fixed
zoom, simulated rounded-percentage collision, restored fit and
locked preview. Native color/visual CTests 2/2; rebuilt local suite
59/59 passed. Other agents' spatial-output/Synapse work was not
included in this commit. Evidence:
 /tmp/am-transform-status.ausX1K/obs.log (red),
 /tmp/am-transform-status.08hT46/obs.log (green),
 /tmp/am-transform-full-test.log.
Physical pan gesture, HiDPI, narrow preview toolbar, other platforms
and live desktop presentation not newly qualified. No installation,
restart or push. See docs/user-guide.md.

## 2026-12-04 — Synchronize canonical inspector and qualify native UI

Vendor Unscene `d108884af7a935454c160c5eb1210451c5c0ef58` via the existing
sync script; SHA-256 verified against origin.json. RED old mirror at
300px/30px font minimum 454px vs 284px viewport; GREEN 150px vs 284px
and 150px vs 234px at 250px, no horizontal scroll. Offscreen also passed.
Added portable shared-inspector CTest, including caption/accessibility,
checkbox click, locked-item and precise unchanged transform checks.
Native-only configuration builds this test independently of POSIX cases;
Linux minimum 50, native minimum 1. Clean OBS32 Linux build and final
caption rebuild passed 58/58 CTests, native-only 1/1, actual isolated OBS
32.2.0 integration probe 39/39 on final module. Prior hosted candidate
25fb9b6 completed all 8 legs in run 47474494196; new revision still needs
hosted confirmation. Original local main (nine unrelated diagnostics
commits ahead of remote) left untouched. No installation or main merge.

## 2026-12-07 — Guarded inspector history feedback (FP-08)

Preserve existing native replay guards, split Undo/Redo callbacks and
publish a bounded latest GUI-thread receipt (collection, source, serial,
message). Existing Source Inspector/native graph feedback and OBS
status bar surface the result; failures also log a reason. No new
polling, modal, history stack or automatic retry. Failed provider or
membership replay is not asserted to be mutation-free. Native OBS can
advance its stack even on skipped operations.

RED isolated native Filters window showed no rejected replay feedback.
GREEN native window 39/39, Source Inspector graph 85/85, including
successful redo and stale Undo/Redo preserving externally edited gamma.
Rebuilt full local CTest 60/60. Evidence: /tmp/am-history-{red,window,dock,full-test}.log.
Other individual rejection categories, status-bar-only presentation,
optional provider integrations and cross-platform paths not independently
requalified. No installation or push.

## 2026-12-07 — Stacked setting labels in responsive properties

User requested captions above fields, especially during responsive reflow.
Auto and 2/3-column modes stack native captions above complete control
cells; narrow panes and wide rows use the original QFormLayout's
WrapAllRows policy. Existing slider/spinbox pairs, group collapse,
field widgets, callback identity and row dividers remain intact. Explicit
native single-column mode restores saved form policy and alignment.
Filter graph cards stack labels above full-width editors and put boolean
labels inline. No new preference or setting schema.

RED property-columns geometry test reproduced side-by-side captions.
GREEN actual OBS source Properties 13/13, Source Inspector graph 86/86,
native Filters graph 39/39, and full local CTest 60/60. Native graph
blank-canvas context probe corrected to locate actual empty space rather
than assume a fixed point after taller cards. Final no-behavior cleanup
rebuild and focused property-columns test passed. Evidence
/tmp/am-stack-{red,section,graph,window-final,full-test}.log.
No live install/push; other platforms, extreme long labels and all
provider-specific property forms not independently qualified.

## 2026-12-07 — Interruptible Audio Mixer / AudioBus flip

Kodi-inspired reversible animation using existing Qt GUI-thread motion. Rapid
reversal retains the original two snapshots, retargets from the last painted
clock sample (not an unpainted intermediate Qt clock value), and reuses the
same click-through overlay inside the newly selected native page. Reverse
again without recapturing. Native selection is immediate; unsafe/hidden/
resized surfaces or reduced motion still settle without decoration. No new
render-thread work or layout animation. RED dock-faces test showed the old
overlay was destroyed; GREEN exact painted image on both reversals, correct
backward geometry, one overlay and settled identity. Full 60/60 CTests;
actual isolated native OBS mixer 11/11, reverse same-frame equality and zero
synchronous front/back paints (initial flip one each). Evidence
/tmp/am-flip-{red,green,full,native}.log. No live-output or cross-platform
performance qualification; no installation or push.

## 2026-12-10 — Shared Synapse video diagnostics reader

Health Stats now reads primary OBS video counters and render pressure from the
byte-identical Renderloom/Synapse `obs_video_diagnostics_v1.hpp` (canonical
commit e1c4193). Existing warning thresholds, interval policy, stream/output
sampling, resource worker and microphone policy remain unchanged. No new
runtime dependency or background poller. A missing primary video counter
snapshot remains unavailable rather than a valid zero sample. Native build,
61/61 CTests (36.99s) and isolated OBS Health Stats fixture 17/17 passed;
actual tooltip sampled render budget, cumulative frame counters, storage and
resource observations; themed warning, placement, settings and disable passed.
No live install or push. Historical report reuse is not part of this change.

## 2026-12-11 — Shared historical diagnostics in native dashboard

Plugin diagnostics → Historical reports opens a separate local review dialog.
Explicit saved log/Windows crash selection, native recording destination
metadata and asynchronous selected-media FFprobe inspection; clear/cancel
and copy sanitized findings. No automatic capture, repair, model request
or new live poller. Four GPLv3 SDK snapshots match canonical Soma commit
5b3711a; original OBS Helper MIT notice retained in the existing packaged
third-party notice asset, verified in private stage. GPLv2-family consumers
not changed. Focused UI RED missing action, GREEN explicit file selection,
redaction, unrecognized crash rejection and clear. Full native build and
61/61 CTests (37.60s); real isolated OBS dashboard 16/16, including five
historical checks and actual generated H.264/AAC MKV metadata via FFprobe.
Existing live counter refresh and closure passed. Synthetic Windows report,
not a real crash; no full playback verification, native Windows/macOS
qualification or live installation. Text/metadata file reads remain synchronous.
No push. Evidence in ignored build/diagnostics-evidence.

## 2026-12-11 — Optional Pluginarium historical review endpoint

Versioned direct main-window QAction aftermarket-historical-diagnostics-v1
opens the same local HistoricalDiagnostics dialog with no request payload,
report transfer or mutation authority. Available only when UI active and
frontend ready; native Settings modal must have the exact expected identity
and QObject ownership under the host main window. The direct dialog is
retired during collection change, safe-mode suspension and teardown.
Recording metadata helper shared with the existing dashboard entry.
Pluginarium's separate GPLv2-family distribution does not copy or link the
GPLv3 parser implementation. Initial paired host test failed because QWidget
ancestry stops at window boundaries; corrected to QObject ownership and
retested. Real isolated OBS pair passed two Settings rounds with local
log import, sanitized module-load report, return to Settings. Standalone
Pluginarium absent-provider path passed separately. Aftermarket native build
and full 61/61 CTests (36.98s) passed. Evidence retained in Pluginarium
build_x86_64/host-evidence/historical-paired. No live install or push;
paired native Tools-window path and safe-mode lifecycle not directly exercised.

## 2026-12-11 — Canonical shared Colorway glyph registry

Own the common GPL-3.0-or-later registry at src/shared-qt/plugin-theme-icons.hpp
(commit 4bff6b88a189d152681645605d8b498248ac689e). Unscene vendors exact bytes;
Colorway still owns registry schema and art. Retain Aftermarket-specific
model-decoration binding and Unscene's versioned source preference, now
available in the common API. Shared cache keys include asset identity,
file metadata, foreground, physical size and DPR. Reject oversized
physical requests before rounding. No new cross-plugin link dependency.

RED missing versioned-source overload; GREEN native row icon, dock title
and source picker tests 3/3 and rebuilt Aftermarket module. Translucent
pixel fixture uses one-level tolerance for Qt's premultiplied RGB rounding.
Actual isolated OBS palette probe passed source/filter/stock checks at
startup and during palette updates in Gruvbox and RosePineDawn.Pine,
both exited 0, no wrong solid pixels. Evidence /tmp/am-palette-native.iSveE9.
No full suite or cross-platform qualification, install or push.

## 2026-12-11 — Shared popup geometry

Own src/shared-qt/popup-geometry.hpp (211c29a268805b61cc9fe1a37c46ff372fb44837,
GPL-3.0-or-later). Command center, dialog fallback and native source picker
reuse common fit/clamp/side-selection helpers. Keep screen resolution,
transient ownership, explicit positions, native dialog modality and
picker's client-area/overlap policy with existing callers. Empty work
area is rejected in native picker. Geometry tests cover negative and
stacked coordinates, exact fit, tiny/invalid work area and side ties.
RED missing API; GREEN rebuilt module and 3/3 selected Qt CTests.
Isolated OBS command-center 28/28, popup-dismiss 14/14, both exit 0.
Unscene/Aftermarket picker integration 6/6, exit 0. Single virtual X11
screen for actual OBS; multi-monitor geometry covered synthetically,
not on a physical multi-monitor desktop. No install/push or full suite.

## 2026-12-11 — Dock attachment cancellation and recovery

b4bd16ac77e90e682e2088354cdb3431f9c1229c cancels pending mixer
attachment retries when AudioBus is explicitly disabled, including
when the dock is unavailable. DockAttachRetry now rejects nested
start/attemptNow calls, does not rearm after callback cancellation,
and guards post-callback access against QObject destruction. Shared
callable lifetime preserves mutable callback state. Cancellation
does not preempt or undo side effects already performed by an
in-flight attach callback. Existing eight-attempt/two-second defaults
and emergency safe-mode marker ownership are unchanged.

RED canceled callback reported success; GREEN expanded retry and
emergency recovery tests 2/2 after final native module rebuild.
Isolated actual OBS mixer flip probe 11/11, exit 0, including
attachment, reversal, single overlay, original widget identity
and narrow layout. This probe does not simulate late mixer creation
followed by disable; that cancellation is covered at retry-unit level.
No installation or push.

## 2026-12-12 — Native source panel docking

Sources toolbar Dock action resolves the selected scene item, opens an
explicitly advertised open_panel source action, or uses the existing
optional Source Dock integration for ordinary sources. Ambiguous selection
is rejected. HyperDSP owns its own UUID-bound panel and remains independent.
Aftermarket suite 61/61; actual isolated OBS probe 14/14 with live Soundcn:
source creation, toolbar button, focus reuse, local pad audio (4800 frames),
catalog/search, download/assignment, existing pad preservation, provenance
and downloaded pad audio. HyperDSP targeted tests 2/2. Evidence retained on
Windows SSD under loam-experiments/sound-pad.EUOR4B. HyperDSP checkpoint
9bde981. No production installation or push; concurrent neural-filter work
remains separate. MIDI, banks, follow-selection and Unscene integration are
outside this initial checkpoint.

## 2026-12-12 — MIDI routing to Sound Pad

Existing unmapped MIDI destination accepts HyperDSP Sound Pad alongside
MIDI Instrument / Chip Lab. Existing action mappings consume messages
first; no new controller subscription or saved settings schema change.
Native virtual ALSA probe RED on missing destination; GREEN 13/13 with
real velocity capture, right-click learn, hide cancellation, new mapping
and disable. CTest 61/61. Physical hardware not exercised. No push.

## 2026-12-12 — Sound Pad bank integration probe

Extended native source-panel probe for HyperDSP's four-bank selector,
per-pad settings dialog, trimmed audio, and on-demand Soundcn assignment
to the original bank while the user changes banks. Tested installed
HyperDSP with unchanged Aftermarket binary: 20/20, no reported leaks.
Added pad text height regression: RED on compact layout; GREEN installed final 21/21. No Aftermarket runtime change; this probe requires the bank-capable
HyperDSP module. No push.

## 2026-12-15 — Shared transform precision
Explicit presets retain exact values independently of original transform. Regression reproduced before fix; local build and 61/61 CTests passed. No live install or push.
