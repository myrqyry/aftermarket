# Native preview editing toolbar / spatial copilot

Status: accepted product direction, implementation and qualification pending.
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
- Annotations and ghost layouts are private operator UI, never scene
  sources, output filters, stream/recording pixels or ordinary projectors.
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

1. Reversible relocation of native contextContainer above canvasEditor,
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
