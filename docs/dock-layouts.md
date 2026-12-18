# Aftermarket dock layouts

Save and restore native OBS dock arrangements using Qt dock state. Aftermarket does not depend on JR Dockie, replace existing docks, or alter scene, audio, or recording settings.

## Use

1. In OBS, open Tools > Aftermarket > Workspace > Dock layouts after the application finishes loading.
2. Arrange the native OBS docks and choose Save current... Give the arrangement a unique name, such as Streaming, Editing, or Audio.
3. Select a saved snapshot and choose Switch to layout (or double-click it). Undo switch restores the previous dock arrangement, once.
4. Use Rename, Update from current (confirmed replacement), and Delete (confirmed removal) from the same Workspace tab.
5. For a one-click layout macro, open Tools > Aftermarket > Workspace > Action strip > Edit buttons and status readouts..., choose Add... > layout, and select a saved arrangement. Turn on the Action Strip if you want the button in the OBS menu bar. Saved layout actions can be reordered and overflow like existing hotkey or dock buttons.

## Checkpoints and companion backups

Open **Workspace checkpoints…** in Dock layouts for named recovery bundles.
These contain the scene collection, dock state and selected Aftermarket
settings. Version-2 bundles account for 15 named stores, including private notes, property presets, graph layouts, mixer groups, loudness and health settings, and the active collection’s MIDI mappings. Version-1 bundles remain readable; missing newer stores in those bundles were not captured. Keep checkpoints and recovery exports private. Dock-only restore and explicit recovery exports are supported;
full one-click workspace restoration is not. If Scene Collection Manager
is loaded, its optional companion backup uses the native backup action and
verifies the resulting file. See the [checkpoint guide](user-guide.md#workspace-checkpoints).

## Safety and scope

- Qt QMainWindow::saveState() captures dock placement, tabs, floating states, sizes, visibility, and window-owned toolbars as supported by Qt. It does not save scenes, sources, stream settings, or audio routing.
- Extended layout snapshots capture named, currently registered docks' requested width/height locks and collapsed states. Switching temporarily expands panels and releases dimension constraints without persisting the temporary unlock, restores native Qt state, applies the saved lock inventory and then collapses the saved panels without animation. The final lock inventory is persisted; this includes clearing locks on live docks not in the saved inventory. Native content minima/maxima still take precedence over requested dimensions. Undo captures the prior arrangement and its lock/collapse state. Rollback is best-effort if a native dock or constraint changes during restoration.
- Layout files use version 2 when extended snapshots are present, checksumming the Qt state and metadata together. Version-1 rows still load and retain their legacy Qt-only restore behavior; they do not encode locks or collapse state. Older Aftermarket builds cannot read version-2 files. Extended rows also capture fixed/docked preview and Auto/Both/Program/Preview/PiP display mode. PiP uses the original Preview and Program widgets; its draggable inset position is session-local, not part of the saved snapshot. Restore creates or removes only the managed Aftermarket preview dock before applying Qt state; unrelated missing docks still block switching. The same OBS central widget is moved, not duplicated. This does not toggle native Studio Mode or change the current scene. Earlier extended rows without preview metadata retain their existing preview behavior. Older builds that supported Studio controls only when docked cannot read snapshots with a non-Auto fixed display mode. Native floating geometry is restored by Qt rather than the ordinary first-float placement helper. Workspace checkpoint dock-only export/restore remains Qt-state-only.
- Snapshots live in a separate versioned plugin_config/aftermarket/dock-layouts.json in the current OBS profile. Their UUIDs remain stable when renamed. The file is atomically saved with Qt QSaveFile, capped in size, and validated with a SHA-256 checksum per snapshot.
- Layout switching refuses a snapshot if one of its required dock IDs is missing. Failed Qt restoration triggers a best-effort rollback to the previous arrangement. Invalid or corrupt files cannot replace already loaded valid snapshots.
- One successful layout switch creates a single in-memory Undo state. No snapshot is automatically restored at startup. Emergency safe mode disables layout management alongside the other Aftermarket UI customizations.
- These files are tied to the available docks and Qt/OBS version, not guaranteed to transfer identically between systems. A dock supplied by another plugin must already be registered before its saved layout can load.

See [Responsive Studio Mode](user-guide.md#responsive-studio-mode) for the monitor arrangement, native transition strip and Fader control.

## Verification

The dock-layouts CTest covers native Qt dock positioning, persistence, rename, update, delete, missing-dock refusal, corrupted saves, and Undo. The layout-strip CTest covers visible one-click routing to a real Qt window, live rename, stale-target disable and persistent action identities. The complete test suite and a disposable real OBS test are required before installation. A native ephemeral OBS test plugin exercised the actual Tools action, Save current dialog, dock relocation, Switch to layout and Undo through the running Qt frontend; each passed and the isolated OBS process exited normally.

This is independent Aftermarket code built on Qt's public API, not an embedded copy of JR Dockie.
