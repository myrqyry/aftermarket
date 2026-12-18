# Aftermarket

Purpose: a plugin-owned, rule-driven runtime UI modification engine for native
interfaces, currently supporting OBS Studio. Preserve native actions and source
state; extend presentation, animation, control forms and layout. Complement
Colorway without requiring it. Keep the core independent of OBS where practical,
without premature rewrites.

Identity: module and config directory use aftermarket; migration preserves the
previous obs-ui-augment configuration and package. Local checkout remains
obs-ui-augment to preserve existing workspace references. No OBS fork or video effects.
Current capabilities include native mixer/AudioBus faces, responsive
property forms, source/filter presets, native command/search surfaces,
theme-aware plugin icons and private contextual notes on scene/source rows.
Native OBS Filters and Source Inspector share a typed filter graph with inline
settings, guarded undo, persistent layouts, HyperShaderFX texture bindings,
HyperDSP standalone/Effect Builder sidechain bindings, and an optional UUID-pinned HyperDSP multiband-to-Framerot control route. General per-parameter modulation, Sight and Timeline sockets remain follow-up work.
The graph offers compact circular controllers, draggable endpoints in Free mode, low-zoom panning and wiring, per-node folding, native action buttons, and a native Output preview with navigation suspension. Optional Properties/Filters tabs retain native transactions. Property columns retain their plan across equivalent native reloads; fixed and docked Studio Mode share responsive controls including preview-first PiP. The graph includes a searchable node picker, a session-local minimap and persistent per-node accents. The native plugin diagnostics dashboard
consumes optional versioned producer telemetry and separates device-wide
VRAM from logical allocation gauges; no shared GPU budget or throttling.
The local runtime target is OBS 32.2.0 / Qt 6.4.2 / Linux X11.
Historical Qt Commander qualification lives in tests/native/qt-commander-layout.py
with its synthetic scene fixture. It exercised actual isolated GUI actions,
layout, reorder/history, invalid drops and free placement without needing
another native probe build; the toolbar and pixel fixtures need requalification for current geometry. It is not a production dependency. See docs/ci.md
for precise artifact and platform boundaries.
See README.md and docs/user-guide.md for current behavior, docs/ci.md
for qualification boundaries, and ACTIVE_WORK.md for historical receipts.
Hosted run 49093383720 at 51bbe6f passed all eight native targets; run
49517356517 at 6815779 stopped in shared-engine macOS ARM64 runner setup,
with native jobs skipped. Local 61/61 CTests and the four-file stage
passed at 6815779. Keep source revision, SDK and runtime evidence distinct;
see docs/ci.md. Local success does not imply hosted or cross-platform
qualification.
