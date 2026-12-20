# Native preview editing toolbar / spatial copilot

Status: native toolbar, private drawing, color tools and independent Live
ink implemented and qualified in isolated X11 OBS. Distinct native transform
modes, broader platform/display support, and copilot handoff remain open.
The requested outcome is the existing native OBS source/context toolbar
above the existing preview, with Photoshop-like editing modes. No separate
annotation dock or duplicate preview as the primary workflow.

## Operator experience

- Persistent, compact, theme-aware tool strip: Select, Move, Transform,
  Crop, Region, Arrow, Freehand, Text; erase/undo/clear and a Copilot
  review action. Contextual tool settings and the original native source
  controls remain accessible beneath or alongside the active tool.
- Move and Transform must be behaviorally distinct, not decorative buttons.
  Selecting an annotation tool temporarily owns preview pointer input,
  without accidentally selecting, moving, cropping or resizing scene items.
  Returning to ordinary editing restores native interaction.
- Rectangle/region annotations express fit, arrangement or keep-clear
  constraints. Arrows express movement; distinguish one-time placement
  from an explicitly requested animation. Text binds intent to geometry.
  Freehand marks are spatial evidence, not implicit executable operations.
- Intent annotations and ghost layouts are private operator UI, never scene
  sources, output filters, stream/recording pixels or ordinary projectors.
  Explicitly published telestration is a separate output path, not a way
  to expose the intent layer.
  Native source Properties, Filters, Interact and source-specific controls
  keep their existing action and visibility semantics. Respect the native
  context-toolbar hide action and Aftermarket's fixed/dockable preview.

## Ownership and implementation direction

Aftermarket owns toolbar relocation, presentation, native tool mode UI and
preview input lifecycle. The local OBS source checkout
/home/myrqyry/obs-dev/obs-studio (32.0.1, 0b1229632) has the direct-child
contextContainer below canvasEditor in frontend/forms/OBSBasic.ui.
OBSBasic_ContextToolbar.cpp controls its visibility and dynamically
rebuilds the source-specific emptySpace content. Aftermarket already moves
the central widget containing both widgets through Panels; preserve the
original instances, layout metadata, and reversible restoration rather
than recreating or reparenting the native source controls. Qualify against
the actually installed OBS version, not only this source checkout.

OBSBasicPreview handles native mouse events and DrawSceneEditing.
Investigate public/plugin-safe display and pointer hooks on the installed
version first; a QPainter child overlay is not assumed to work over the
native GPU display. If preview editing or rendering cannot be made safe
through a plugin, identify the minimum OBS frontend seam for the maintained
fork rather than adding a second renderer or patching private memory.
No fork changes are approved by this document.

Soma owns interpretation and reviewed actions. Its existing
src/soma/obs-actions.hpp validates set_scene_item_transform and checks
identity, expected transform, lock state, and readback. Its inspection
and evidence paths already expose scene placements and frame capture.
Use a bounded, versioned annotation exchange containing scene/collection
identity, canvas dimensions, coordinate space, source/item identity,
gesture type, points and optional explicit text. Never transmit raw scene
settings or credentials. Resolve layout geometry deterministically where
possible; optional vision/LLM understanding assists ambiguous intent.
Timeline owns animation/keyframe execution when explicitly requested.
Reuse a discovered cross-plugin contract rather than creating an
unnecessary second transport.

Reference: https://github.com/exeldro/obs-draw/blob/master/draw-dock.cpp
demonstrates OBSQTDisplay drawing, event filtering, coordinate conversion
and transformed scene-item hit testing. Its draw source is not suitable
as the private annotation surface. Respect GPL terms for any reused code.

## Delivery slices and acceptance

1. Implemented: reversible relocation of native contextContainer above canvasEditor,
   with actual native source controls retained. Verify fixed/dockable,
   floating, Studio Mode, narrow width and unloading/restoring.
2. Real exclusive editor modes on the native preview; default native
   behavior unchanged. Test mouse ownership, Escape/cancel, disabled or
   locked preview, keyboard focus, scene switches, drag capture and unload.
3. Operator-only geometry overlay: rectangle, arrow, freehand and text,
   undo/clear; test letterboxing, device pixel ratio, zoom/pan, group
   transforms, preview vs program, and prove stream/record/projector
   isolation. No automatic mutations.
4. Soma receives selected source identities and annotated geometry,
   returns deterministic or model-assisted reviewed layout proposals.
   Ghost bounds match validated transforms; reject stale scene/collection/
   source/transform or unsupported geometry. Explicit apply, readback,
   and undo through existing scene editing history where supported.
5. Explicit motion-path handoff to Timeline with keyframe preview;
   qualify against the real Timeline interface before offering animation.

Final acceptance is the full native toolbar and real annotation-to-
review-to-apply workflow. A toolbar relocation, mockup, schema or
passing geometry unit test alone is not completion. Preserve the separate
unfinished Soma UX onboarding work in its own roadmap.

## Expanded telestration blueprint (2026-12-06)

Source: supplied "Competitive Product & Design Blueprint: Sightline
(obs-sightline)" targeting obs-draw v0.3.3, attachment
Pasted text(20261207-030941).txt, phases 1–5. This is supporting design
research; the native preview-first product direction above takes
precedence over its independent dock/global-overlay-first assumptions.
Its incumbent bug claims, latency figures, pack sizes, and zero-drop
guarantees are not verified implementation receipts.

### Three distinct channels

- Private intent: geometry and text for layout/transform and motion
  requests; never publishable as pixels by an approval shortcut.
- Human presentation ink: explicit broadcast-enable/publish state,
  separate from normal editing; optional scene-local and global output
  paths only after channel ownership, transition and teardown tests.
- Agent staging: bounded draft annotation objects, never on-air until
  explicit operator approval; emergency mute for published agent ink.
  No default auto-air, output-channel acquisition on load, or ambiguous
  Space shortcut shared with preview pan, snap and approval.

Use retained vector nodes with stable IDs, normalized canvas coordinates
plus captured scene/collection identity, geometry, style, provenance,
lifetime and separate undo/redo histories. Bounded byte/point budgets and
transactional command queues are preferable to full-frame raster undo.
Start with deterministic fitting and editable raw paths; a classifier
and morph are optional after meaningful recognition measurements.
Separate erasing from opacity. Preserve native theme/palette, adapt the
compact strip to small widths without replacing the requested above-
preview placement, and use existing Colorway-compatible glyphs.

### Reuse and staged expansion

| Blueprint feature | Integration owner / design boundary |
|---|---|
| Native toolbar, shape/arrow/text/spotlight tools, editable vectors, stylus, ink presets, undo, zoom and pan | Aftermarket and a reusable annotation core; native tool input ownership and preview-only rendering first |
| Human global/per-scene telestration, live cursor, projection, desktop overlay, legacy draw API | Optional later output adapter; explicit arming, ownership and collision tests; do not claim full obs-draw parity yet |
| Smart Ink beautification | Local deterministic fitting first; optional measured local classifier with raw revert |
| Semantic snap, OCR anchors, depth/matting, subject lock, per-ROI visual decay | Sight and existing frame pathways first; inspect contracts before adding any new capture or inference |
| Voice director | Sound's existing local speech/transcript capabilities; explicit PTT/utterance boundaries, no redundant mic pipeline if existing contract suffices |
| Agent canvas, structured inspect/upsert/remove, approval | Soma/Synapse and existing inter-plugin interfaces; optional external loopback MCP adapter later, not a second inference server |
| Motion path animation | Timeline; reviewed keyframes and transform readback |
| Smart expiry and fade | Annotation core, with optional Sight change signals and Sound speech-pause signals |

Check obs-framebridge for existing frame access; AppBridge is currently
application media transport, not established annotation transport.
Frame tapping/readback must be bounded and measured, not called
zero-copy or nonblocking without evidence. ML is off the render thread;
prioritize the broadcast and verify actual frame timing. No guarantee of
zero dropped frames. Local-first, no silent cloud substitution, and no
model download/activation merely because a tool is selected.

Remaining blueprint features are candidates, not completed or
automatically accepted requirements. First prove private native
annotation-to-reviewed-action; later qualify explicit broadcast
telestration, then each perception and external control extension.

### Relocation receipt

Aftermarket now moves the original contextContainer ahead of canvasEditor
in the existing vertical layout on UI activation. It does not reparent
or replace source-specific controls. Normal toolbar hide/show is still
OBS-owned, and destruction restores the original relative position.
Synthetic Qt tests cover fixed/dockable, visibility, restoration and
destruction. Full 58/58 CTests; isolated OBS native source-toolbar probe
6/6 (actual widget identities, above-preview geometry, native toggle,
Studio Mode and return to ordinary preview). Evidence:
 /tmp/am-spatial-toolbar-full.log and /tmp/am-source-toolbar.dlBBNS/obs.log.
No live OBS installation, mixed-DPI/Wayland or live performance
qualification; toolbar modes/annotation engine are still unimplemented.

### Private annotation slice receipt

The existing contextContainer now owns a small native tool rail. Edit
delegates native OBS input unchanged; Region, Arrow and Ink consume
preview mouse gestures, with normalized retained geometry, last-mark undo,
clear, and Escape to native editing. Marks are session-only, capped at
128 objects and 1024 points per freehand object. No source or output
channel is created, and no model call or scene mutation is performed.
The private input-transparent, non-focusable Qt transient surface follows
the existing Aftermarket X11 transform-overlay mechanism. It is not an
OBS graphics callback, and its content is not supplied to libobs.
The first slice supports X11/xcb and fitted, unlocked previews only;
custom zoom/pan and other platforms disable drawing instead of guessing.
Scene/collection/studio changes and hiding the native toolbar clear marks;
canvas dimension changes invalidate prior geometry. No continuous GPU
readback or inference; unchanged overlay paint state is not re-rendered.
Native Select/Move/Transform/Crop remain one native Edit mode pending
an appropriate native frontend seam; do not add cosmetic duplicate modes.
No text, source binding, stable cross-plugin object IDs, proposal transfer,
ghost apply, redo, publish path, or Timeline handoff yet.

RED missing spatial-tools API; GREEN 59/59 serial CTests, including
native-event pass-through versus annotation ownership, normalized region,
undo, invalidated gesture and restoration. Isolated native OBS probe
9/9: tool presence, fitted readiness, region, input-transparent surface,
rendered widget alpha, two-step undo, Escape and native toolbar hide.
Evidence /tmp/am-spatial-mode-full.log and /tmp/am-spatial-tools.61JaFj/obs.log.
The widget grab proves private widget rendering, not composited visibility
on the user's actual desktop, output frame isolation via captured broadcast,
mixed-DPI accuracy, live latency, or Wayland/macOS/Windows support. Live OBS
was not changed. Existing unrelated AutoMoc warning observed.

### Studio / Live ink and color receipt

Requested extension: native color chooser and eyedropper, a private
Studio layer and an audience-visible Live layer, with a layer selector
and independent On air visibility. Both layers have separately retained
marks and undo/clear; per-mark RGB color survives later color changes.
Studio is the default, with no output source attached. Selecting Live
switches to the Live layer off air (**LIVE (OFF AIR)**); click **On air**
to publish it to program output. Switching to Studio keeps Live ink on air.
On air toggles the retained Live layer without copying Studio geometry or
deleting the hidden Live marks. Returning to the Live layer preserves the
explicit off-air/on-air state and never auto-enables On air. Scene/collection/studio
mode changes and native toolbar hiding clear both layers and detach
the Live output. The private layer remains separate from OBS Studio Mode.

Live uses a private, disabled-in-add-source-list OBS source on a free
high output channel (7–63); no existing source is deliberately replaced.
The adapter checks ownership on its GUI timer, fails closed if ownership
is lost, and releases only its own channel. No scene item, persisted
source, remote agent or automatic publication of Studio ink is created.
The channel check/set is not an atomic reservation against arbitrary
third-party threads; simultaneous allocation remains an integration risk.
Live vectors rasterize to a bounded 1280x720-or-smaller aspect-preserving
RGBA image only on changes. Rendering uploads on the OBS graphics path
and draws the texture into program output; interim drag snapshots are
limited to the 100 ms GUI tick, final commit on release. No claim of
zero overhead or resolution-independent GPU vector rendering.

Color sampling uses a one-shot normalized-coordinate copy of a single
pixel from the actual OBS main rendered texture (RGBA/BGRA SDR formats),
with completion on the GUI thread and a 750 ms timeout. No OS desktop
capture or screenshot of Qt chrome. The explicit sample can cause a
small graphics readback stall; no continuous sampling. The native
QColorDialog is opened without blocking the event loop. Live drawing
and eyedropper currently do not support OBS Studio Mode's separate
preview scene; unsupported sampling leaves the color unchanged. The
existing fitted, unlocked X11 preview restriction remains.

RED tests for missing color/layer support and for release-only live
strokes; GREEN native probe 23/23 (actual main texture red fixture,
eyedropper red, chosen green, Studio pixel isolation, green Live pixels
during drag and after release, visibility restores red, occupied high
channel preserved, toggle/cleanup). Full serial CTest and native evidence:
 /tmp/am-spatial-live-final-full.log
 /tmp/am-spatial-live-final-native.log
 /tmp/am-spatial-tools.FJV29N/obs.log.
This qualifies actual program texture in isolated OBS, not encoding/
network output, HDR, production performance, or other OSes. Soma and
Timeline annotation handoff, text/shape recognition, separate native
Move/Transform/Crop, and agent staging remain unimplemented.
