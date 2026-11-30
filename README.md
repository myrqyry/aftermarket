# Aftermarket

**Beyond factory spec.**

A native runtime UI modification engine for OBS Studio. Customize how OBS
looks, moves, and feels without replacing its native controls, forking OBS,
or changing the video compositor. Aftermarket complements Colorway:
the theme supplies the visual identity, and Aftermarket extends interaction,
layout, and presentation.

| Native mixer, reimagined | AudioBus routing |
| :---: | :---: |
| ![Native rotary mixer with a single compact footer](docs/screenshots/readme/aftermarket-single-row-mixer.png) | ![The alternate AudioBus patchbay inside the Audio Mixer dock](docs/screenshots/readme/audiohub-activity-outlines.webp) |

[Getting started](#getting-started) · [Audio and routing](#audio-and-routing) · [Workspace](#workspace) · [Sources and navigation](#sources-and-navigation) · [Menus](#menus) · [Appearance and motion](#appearance-and-motion) · [Install](#install-locally-linux) · [User guide](docs/user-guide.md)

> **Development preview.** Linux/X11, OBS 32.2.0 and Qt 6.4.2 are the
> locally exercised runtime target. No public binary release is established.
> [Verified test packages](https://github.com/myrqyry/aftermarket/actions/runs/46234746707) · [Install locally](#install-locally-linux)

## Getting started

Install a matching package or [build locally](#install-locally-linux), then
restart OBS. Open **Settings → Aftermarket** for regular preferences, or
**Tools → Aftermarket → Workspace** for detailed editors and per-target rules.
Enable only the enhancements you want; native OBS controls and settings
remain the source of truth.

## Audio and routing

### AudioBus

Turn the Audio Mixer into a two-sided dock. Click **AudioBus** at the bottom
to reveal a patchbay for OBS's native tracks 1–6 and monitoring; click
**Audio Mixer** to return to the original controls.

- Select a source and click a destination to toggle its native route, or drag
  a connection. All wires are shown by default.
- The headphones node controls the source's native monitoring mode.
- Distinct theme-derived outlines show selection and measured audio activity,
  without modifying signal flow.
- Five compact output loudness dots beside AudioBus: momentary, short-term, integrated, LRA and true peak, with track selection, target and reset in the mixer menu. Real EBU R128 measurements from bundled [libebur128](https://github.com/jiixyj/libebur128), not channel-peak estimates. Inspired by [Loudness Dock](https://github.com/norihiro/obs-loudness-dock/).
- The three-dot title menu contains routing options, refresh, hidden-source
  controls and the original OBS Mixer options popup.
- One compact footer holds AudioBus, the native layout and Advanced Audio
  Properties icons, and loudness dots. Floating docks without an accessible
  header menu get a small overflow button in the same row.

| AudioBus in the current OBS build | Native monitoring menu |
| :---: | :---: |
| ![Live source and track activity in AudioBus](docs/screenshots/readme/audiobus-current.webp) | ![Native OBS monitoring modes](docs/screenshots/readme/audiohub-monitor-menu.webp) |

### Mixer controls

Keep the familiar native mixer or customize selected channels:

- Rotary gain controls with optional integrated peak rings.
- Per-source audio-reactive gradient faders and native meter color modulation.
- Compact Pan and Sync controls that operate native OBS source properties.
- Channel widths independent of source-name length, with readable labels.
- Compact rotary mixer channels in both orientations: native dB value below gain, orientation-aware control pairs spaced to the gain face (left/right in stacked channels, above/below in side-by-side channels), title state styling and a right-aligned three-dot source menu in the header. Pan and sync use 32px theme-aware single-scale faces (no center pointer on sync) and the gain knob’s relative drag direction. Endless relative sync encoder (Shift for fine adjustment); right-click for exact milliseconds. Double-click any mixer knob to reset (gain 0 dB, pan center, sync 0 ms); reset actions are also available in the knob context menus.
- Responsive mixer grid: up to four columns for horizontal-fader rows, and automatic wrapping of compact side-by-side rotary strips when all rows fit. Auto mixer grid toggle in the title menu.
- Persistent channel order: unlock in the mixer title menu, drag source names,
  then lock again. AudioBus follows the same saved order; reset restores native order.

| Responsive rotary mixer (wide dock) | Native gradient faders |
| :---: | :---: |
| ![Four-column rotary mixer with native channels](docs/screenshots/readme/mixer-rotary-grid.png) | ![Native OBS faders with gradient tracks](docs/screenshots/readme/mixer-faders.png) |

![Side-by-side rotary channels wrap into rows when dock height allows](docs/screenshots/readme/mixer-rotary-columns.png)

The rotary screenshots show the revised single-scale side controls, reclaimed channel header, and compact grid in isolated OBS 32.2.0 sessions using the native dark theme and Colorway Fluffy Dark. To adjust sync, drag up/right or down/left, or scroll (10 ms per pixel of combined drag or wheel detent), hold Shift for 1 ms, or right-click for exact entry. The indicator turns continuously; the actual offset is clamped, not wrapped.

**Optional independent device sends:** install [Exeldro's Audio Monitor](https://obsproject.com/forum/resources/audio-monitor.1186/) to expose playback devices below the native track nodes. Drag a source to a device; right-click its wire for independent mute, gain, pan and delay. Choose visible destinations from the mixer title menu. Existing Audio Monitor filters are not taken over by Aftermarket. Without the plugin, the native graph works normally.

The mixer still belongs to OBS. AudioBus does not implement a second audio engine or DSP graph; optional device sends use the Audio Monitor plugin's own filters. [Detailed mixer guide](docs/user-guide.md#mixer-and-audiobus).

## Workspace

The main **Tools → Aftermarket → Workspace** window contains seven tabs:
Menus & widgets, Mixer, Gradients, Panels, Action strip, Dock layouts and
Cue Deck. Quick Find, Command Center and Emergency restore are the other Tools
commands. Routine preferences remain in OBS Settings. The Workspace uses compact native sections, a plain theme-palette surface, context-specific controls, searchable mixer sources, and a two-pane cue-step preview.

### Docks and layouts

**Tabs in titlebar** replaces duplicate titles in supported native tab groups
with their existing tabs at the top. Tabs inherit the dock font, theme-aware
icons and optional gradient fill/accent. Hover a tab for its own three-dot
menu, without moving the label or selecting the tab; right-click also works.
Disable the option in the dock menu to restore ordinary titles. Floating
and ungrouped docks recover their native titlebar. Custom title widgets
and vertical tab layouts retain the ordinary layout.

| Native titlebar tabs | Hover-only overflow |
| :---: | :---: |
| ![Scenes and Sources tabs with theme-aware icons](docs/screenshots/readme/aftermarket-title-tabs-icons-dark.png) | ![Overflow on an inactive tab](docs/screenshots/readme/aftermarket-tab-hover-overflow-dark.png) |
| ![Light theme titlebar tabs](docs/screenshots/readme/aftermarket-title-tabs-icons-light.png) | ![Light theme hover menu button](docs/screenshots/readme/aftermarket-tab-hover-overflow-light.png) |


Native dock titles get theme-aware icons and compact three-dot menus for
supported collapse, float, close, and per-dock dimension settings. Set a width
and height or lock either axis independently, respecting the content minimum.
Roll up a dock without
destroying its contents. Restore the original preview or make it a movable
native dock, including responsive Studio Mode.

When the Colorway theme package provides its plugin-icon registry, Aftermarket
uses the registered source/filter types and exact dock IDs (or the verified SourceDock and QuickAccessDock widget classes for dynamically named docks) to display the custom
glyphs in its source picker, Source Inspector, Quick Find, dock title bars,
and the native Sources list and Filters dialog. Native Sources rows reuse
the existing icon slot; filter rows receive a mouse-transparent glyph beside
their native name. The exact native source model name resolves to a libobs
source, and native filter item data resolves directly to a libobs filter.
Selection changes follow the view palette; emergency recovery restores
original pixmaps and removes only Aftermarket-owned filter glyphs.
The registered monochrome artwork is tinted at runtime to the actual Qt
foreground, selected text or disabled text color, preserving its alpha and
scaling. Palette changes retint existing decorations without altering list
selection or filter settings. Colorway still ships both fixed-ink polarities
for standalone use. See [Colorway plugin icons](https://github.com/myrqyry/colorway/blob/main/docs/PLUGIN_ICONS.md) for the artwork and exact registration coverage. Unknown IDs and missing assets retain the original or
generic icon. No external plugin is required
or patched, and the stock OBS source tree is not rewritten.

Save complete dock arrangements with **Tools → Aftermarket → Workspace → Dock layouts**.
Switch between saved arrangements, or undo the last switch. Layout snapshots
preserve native dock placement, not scene or audio settings.

**Workspace checkpoints** extend the layout manager with named local recovery bundles:
the freshly saved OBS scene collection, native dock state, and selected Aftermarket settings.
Restore docks independently or export scene/settings files for deliberate recovery.
No live scene collection or settings are overwritten.
If [Scene Collection Manager](https://obsproject.com/forum/resources/scene-collection-manager.1434/)
is loaded, optionally create a verified companion backup in its native backup library and open
its manager directly from Dock Layouts.

Optional [Source Dock](https://obsproject.com/forum/resources/source-dock.1317/) panels
receive the native Aftermarket header controls and a shortcut to Source Docks settings.
Use **Pin to workspace** in Quick Find to create an actual Source Dock without switching scenes.
The optional Source Dock workspace-api fork supplies a native pinning API,
independent SDR preview refresh (Live, 30, 15, 10, 5, 2, 1 FPS or Freeze),
controls-only mode and cached resolution (2048, 1280, 640 or 320 px).
Hidden previews release their cache and showing reference. Stock 0.5.1
supports the guarded pinning adapter but not these new preview options.
The fork retains upstream module identity and license; no public fork
release is established.
Optional [Frame Interleave Filter](https://obsproject.com/forum/resources/frame-interleave-filter.1618/)
adds **Off-air frame limit** to eligible asynchronous video sources in the Quick Find
context menu; the original filter handles activity-aware frame dropping.
Workspace checkpoints capture Source Dock settings and Frame Interleave filters through the native scene collection. Neither integration replaces the underlying source or Program renderer.

| Native dock headers | Saved dock arrangements |
| :---: | :---: |
| ![Native OBS docks with compact title controls](docs/screenshots/readme/dock-all-overflows.webp) | ![Workspace Dock layouts tab with saved arrangements](docs/screenshots/readme/dock-layouts.webp) |

| Compact Studio Mode | Wide floating Studio Mode |
| :---: | :---: |
| ![Stacked native Preview and Program](docs/screenshots/readme/studio-compact.png) | ![Side-by-side native Preview and Program with horizontal transition strip below](docs/screenshots/readme/studio-wide.png) |

### Action Strip

Put useful controls in the existing menu bar: OBS and plugin hotkeys,
dock show/hide buttons, live status, saved dock layouts, Cue Deck sequences, and Quick Find.
Reorder them directly or use the editor. Extra items move to overflow instead
of being clipped. The optional hamburger menu frees additional space.

![Configurable native OBS Action Strip](docs/screenshots/readme/action-strip.webp)

[Workspace guide](docs/user-guide.md#workspace-and-dock-controls) ·
[Dock layouts reference](docs/dock-layouts.md)

### Cue Deck

Use **Tools → Aftermarket → Workspace → Cue Deck** to create named sequences of saved
dock-layout changes, native OBS or plugin hotkeys, and timed waits. Reorder
steps, run or stop a cue, and optionally pin it to the Action Strip.
Existing plugin hotkeys—including Exeldro Move actions when registered by
OBS—can be used without replacing their effects. Cue Deck checks for missing
actions before running, and runs only when you explicitly invoke a cue. Hotkey
actions themselves can change what's on air.

[See Cue Deck instructions](docs/user-guide.md#cue-deck)

## Sources and navigation

### Compact Add Source

On compatible OBS 32.2 installations, replace the oversized source chooser's
layout with a compact panel beside Sources.

- **Add new:** click a source type once to create it and open OBS Properties.
- **Add existing:** browse compact source thumbnails, filter by type and
  source name, select a result, and use OBS's native Add existing action.

Both modes share the native visibility option. OBS retains source identity,
creation, selection, undo, and Properties. The original standalone chooser
remains available in Settings.

![Compact Add new and filtered Add existing views](docs/screenshots/readme/embedded-source-picker.webp)

### Command Center and Source Inspector

The centered menu-strip field opens a keyboard-navigable command palette.
Use `@` to find sources, scenes and filters, or `/` for Aftermarket commands
and registered OBS hotkeys. Hotkeys require explicit confirmation. Source
results pin the optional native Source Inspector dock without changing scenes.
Select a search result and press **Shift+Enter** or **Inspect property keys**
to see its declared OBS setting IDs, types and scalar values without editing it.
Open **Docks → Source Inspector** to follow source selection, see the scene-item
transform, save/load named transform presets, add/search/toggle/reorder/remove
filters and check scene references, or open native Properties and Filters.
Transform loads and filter edits participate in OBS Edit → Undo/Redo. [Command center guide](docs/user-guide.md#command-center-and-source-inspector).

### Contextual notes

Private notes attach to scenes, shared sources, filters or specific scene
items. Right-click a native Scenes or Sources row and choose Add note; its
small information glyph appears on the row when a note exists. In Quick
Find, right-click a result and choose Add note; in the
command center, right-click an @ result. The Source Inspector supports notes
on its source heading, transform context and filter rows. A small circled
information symbol appears only when a note exists: hover to read the native
tooltip, click to edit. Search scene, source and filter notes through @.
No notes dock or broadcast source is required.

| Native Sources note marker | Native Scenes note marker |
| :---: | :---: |
| ![Source note marker beside visibility and lock](docs/screenshots/readme/source-notes.png) | ![Scene note marker at the trailing edge](docs/screenshots/readme/scene-notes.png) |

![Native note tooltip](docs/screenshots/readme/note-tooltip.png)

Notes live in a local, owner-only `context-notes.json` file, separate from
scene exports and workspace checkpoints. Back it up independently.
Scene grid mode and scene rows without enough spare width retain the
context-menu action without a marker. [Notes guide](docs/user-guide.md#contextual-notes).

### Quick Find

Click outside either the compact Add Source picker or the Quick Find popup to dismiss it.

Open **Tools → Aftermarket → Find Sources…** to search the current scene
collection across named canvases by source, scene, filter, type, file path, or URL. Filter by scope, discovered type or canvas; inspect individual usages, reveal supported placements in Unscene without changing the live scene, and see live updates while the popup is open. Open native
Properties or Filters, or jump to the scene. Studio Mode navigation targets
the preview rather than the on-air program. Assign an OBS hotkey or add the
palette to the Action Strip for faster access.

![Quick Find returns a source and its existing filter](docs/screenshots/readme/quick-find.webp)

[Source and navigation guide](docs/user-guide.md#sources-and-navigation)

## Menus

Long choice menus use balanced compact columns while keeping every native
action available. The ordinary Source context menu stays a familiar single
column. Popups remain on their invocation monitor; nested menus align to
their triggering row, including on offset dual-monitor layouts.

| Native source menu | Augmented source menu |
| :---: | :---: |
| ![Default OBS source context menu](docs/screenshots/readme/menu-disabled.png) | ![Aftermarket menu icons](docs/screenshots/readme/menu-enabled.png) |

![A compact Filters Add submenu attached to its actual parent menu](docs/screenshots/readme/filter-submenu-anchored.webp)

Native Qt tooltips have a configurable maximum width (360 logical px by default), with automatic wrapping and a native unlimited option.

Compact columns are reserved for flat choice lists. Menus containing visible submenus (including More actions) retain native layout and compact row spacing.

Customize specific native menus in Workspace → Menus & widgets: add icons, hide
unwanted commands, explicitly move entries into More actions, add trusted
executable commands, and display checked submenu values. The searchable
theme/style picker makes long Appearance lists easier to navigate.

[Menu customization and live rules](docs/user-guide.md#menus-and-rules)

## Appearance and motion

Aftermarket works with the existing OBS theme rather than imposing a new
palette. Optional refinements include:

- Alternating Scenes and Sources row backgrounds with adjustable strength.
- Theme-colored transform selection frames and handles.
- End or middle ellipses for long labels, while preserving actual names.
- Hover-revealed dock overflow buttons, including the Audio Mixer; keyboard access and open-menu feedback remain available without shifting titles.
- Theme-aware Settings gear anchored at the far-right edge of the native menu bar, independent of the optional Action Strip and transient health warnings.
- Responsive source/filter property columns (Auto, 1, up to 2, or up to 3), including independently reflowing collapsible native property groups. Auto measures available width, prefers two useful columns over three cramped ones, keeps paths and oversized controls full-width, and adds subtle theme-aware row dividers.
- Named source/filter property and whole filter-chain presets directly in the native Defaults/OK/Close footer, with portable JSON import/export.
- Gradient tracks and optional native dock titlebar accents or full-header gradients: Flow, Reverse, Ping-pong, Breathing, Shimmer, Drift, Aurora, Tide, Bloom, Orbit, Nebula, Vortex, Ripple and Static, using one shared palette, loop and clock. Organic styles deform and blend cyclic color bands; spatial styles render radial, spiral and mesh color fields in two dimensions; loop durations extend to 60 seconds, with adjustable 50–400% gradient size, independent 0–200% titlebar tint strength and 0–100% accent strength. Both strengths default to 100% (the existing appearance); zero restores native surfaces and keeps a functional gain arc. Native meter colors are independent.
- Animated menu artwork (soft, pop, spin, fade and lift), dock collapse, and a two-sided perspective flip between Audio Mixer and AudioBus. Aftermarket-owned dock, Studio and Action Strip toggle controls have subtle animated state feedback. Bounded elapsed-time steps, partial repaint regions and idle timers reduce GUI work. Disable Motion for immediate transitions.

| List backgrounds | Transform selection |
| :---: | :---: |
| ![Alternating rows in OBS lists](docs/screenshots/readme/alternating-scenes-sources.webp) | ![Theme-colored source selection and transform handles](docs/screenshots/readme/transform-modern.png) |

![Native Color Correction filter settings reflowed into three columns](docs/screenshots/readme/responsive-filter-properties.webp)

![Aligned label and editor columns inside a native property section](docs/screenshots/readme/responsive-section-controls.png)

![Native filter fixture with speech-recognition dropdowns and timing fields in adaptive columns](docs/screenshots/readme/aftermarket-adaptive-filter-columns.png)

The speech-recognition example is a synthetic native filter fixture, not a
running speech model. The section detail is cropped from a real isolated native properties
dialog using a synthetic Camera Controls group, not a physical camera.

**Property presets:** choose a saved preset, Load, Save a new preset, or use
the overflow menu to update, rename, delete, or undo the last load. Presets
are scoped to the exact source/filter type. In Filters, toggle **Whole filter chain** in the overflow menu to save or replace an ordered chain, including settings and enabled state. Import/export supports both preset scopes. Native Defaults and source
OK/Cancel remain intact. See [property presets](docs/user-guide.md#named-source-and-filter-presets).

### Soft Touch material

With a generated [Colorway Soft Touch style](https://github.com/myrqyry/colorway/blob/main/docs/SOFT_TOUCH.md)
selected, Aftermarket adds sculpted rotary gain, pan and sync faces, recessed
pressed/checked controls and softly illuminated header and toggle buttons.
Ordinary themes retain their existing rendering. The opt-in painter uses
the active palette and existing motion path; no additional animation timer
or graphics-effect widget is introduced.

![Soft Touch rotary detail in Rosé Pine](docs/screenshots/readme/soft-touch-rotary-detail.png)

[Appearance and motion guide](docs/user-guide.md#appearance-and-motion)

### Health and restart

Conditional performance alerts show when OBS detects new frame loss, stream connection problems, sustained CPU/GPU/render pressure or confirmed playback problems in active Streaming Media/Audio sources. Media alerts use optional fresh source telemetry and do not equate decoder stalls with outgoing network problems. The command-field indicator hides after recovery and exposes detailed metrics on demand. It compacts to an icon on narrow launchers and falls back to the status bar when the command field is hidden. Existing status-bar/menu-bar placements remain selectable.

Optional Restart OBS command (Tools → Aftermarket, configurable native hotkey, or action-strip button) uses OBS's ordinary close and a separate process that waits for the original instance to exit before relaunching.

## Settings and Workspace

Open **OBS → Settings → Aftermarket** for normal preferences.
Use the native Apply, OK, and Cancel buttons. The six pages are
Appearance, Menus, Mixer, Gradients, Panels, and Action strip. Compact native sections keep related controls together; Gradients includes an editable theme-aware palette preview and color picker.

![Aftermarket's native OBS Settings page](docs/screenshots/readme/aftermarket-obs-settings.webp)

All Aftermarket tools are grouped in a single **Tools → Aftermarket** submenu. For advanced per-target rules, open **Tools → Aftermarket → Workspace**.
Capture an actual menu or widget, browse its native identity, and customize
supported targets. Detailed gradient and mixer editors are available there too.

## Install locally (Linux)

Requires matching libobs and OBS frontend API development packages,
Qt 6 Widgets and SVG, CMake, Ninja, and a C++17 compiler. Linux tests also
require Xvfb and xauth for isolated native popup geometry checks. Point CMake
to the development libraries matching your installed OBS.

```sh
cmake -S . -B build -G Ninja -Dlibobs_DIR=/usr/local/lib/cmake/libobs -Dobs-frontend-api_DIR=/usr/local/lib/cmake/obs-frontend-api
cmake --build build
ctest --test-dir build --output-on-failure
./scripts/install.sh
```

Restart OBS. The installer places the required restart helper beside the plugin binary and preserves existing themes and configuration. For same-name upgrades, back up the previous module outside the plugin directory before installing. Optional companion plugins are installed separately.
The module and configuration directory are now named aftermarket. The Linux installer moves the legacy obs-ui-augment package outside OBS’s search path; existing settings migrate as a complete directory on the next launch. See the [upgrade guide](docs/user-guide.md#upgrading-from-obs-ui-augment).

**Compatibility:** Runtime verification currently covers Linux/X11,
OBS 32.2.0 and Qt 6.4.2. The native column layout adapter targets Qt
6.4.2 and 6.10.2, requiring the
matching Qt private development headers (qt6-base-private-dev on Debian/Ubuntu)
and runtime; other versions retain compact native rows. Other platforms,
DPI configurations, and OBS versions need additional verification.

## Build and verification

At source checkpoint `20e0b2e`, all eight OBS 32.2.0/33.0.3
platform/SDK jobs passed in [the November 29 workflow](https://github.com/myrqyry/aftermarket/actions/runs/46234746707).
The latest local suite passed 49/49 CTests. Recent isolated Linux OBS32
probes verified titlebar tabs (25 checks each in dark and light themes),
the consolidated mixer footer (9 checks), and adaptive filter columns
(4 checks plus 10 existing group-layout checks). These are scoped
runtime checks, not blanket cross-platform acceptance.

The [shared CI workflow](.github/workflows/ci.yml) selects eight OBS
32.2.0 and 33.0.3 build targets: Linux x86-64, Windows x64, macOS Intel
and macOS Apple Silicon. Both Linux legs require at least 49 native CTests
without skips. The shared engine is revision-verified and reused across
OBS versions; Linux SDK caching verifies the exact build environment and
installed SDK receipt before reuse. Windows and macOS build and inspect
production packages; native interactive runtime qualification remains separate.

Packages are downloadable CI test artifacts, not automatic releases.
Keep the restart helper alongside the plugin binary and preserve the GPL
license and bundled libebur128 notices. Download the package matching your
OBS version and platform. Restart-helper runtime behavior has been verified
on Linux; Windows/macOS native execution remains unverified.

A separate clean local OBS 33.0.3 build using FFmpeg 8.1.3 passed 49/49 CTests and the modern package gate; OBS 32.2.0 also passed 49/49 locally. These checks do not establish full OBS33 frontend runtime acceptance. See the [CI guide](docs/ci.md) for package
verification, SDK setup and historical qualification details.

## Recovery and documentation

**Ctrl+Alt+Shift+F12** or **Tools → Aftermarket → Emergency restore** restores
native UI presentation without deleting your Aftermarket settings, scenes,
or routing. The safe-mode marker persists across restart. Resume explicitly
when ready.

- [User guide](docs/user-guide.md) — detailed controls, configuration, runtime behavior, and limitations.
- [Dock layouts](docs/dock-layouts.md) — saving, switching, rollback, and compatibility.
- [Verification and development history](ACTIVE_WORK.md) — implementation checkpoints and real runtime evidence.

Screenshots are captured from isolated OBS sessions with native themes and Colorway. The single-row mixer, adaptive filter fixture and tab headers are from November 28–29, 2026; the Soft Touch crop shows its earlier rotary-material checkpoint. Other captures illustrate verified features and may predate subsequent UI refinements. The project is independent of OBS Studio and does not replace its
theme system or streaming compositor.

## License

Copyright © 2026 myrqyry.

Aftermarket's original software is licensed under the [GNU General Public
License, version 3 or later](LICENSE) (GPL-3.0-or-later). You may use,
modify, and redistribute it under those terms. When distributing binaries,
provide the corresponding source as required by the GPL. The canonical
source repository is https://github.com/myrqyry/aftermarket.

The bundled libebur128 library and its queue header retain their original
MIT and BSD-3-Clause terms; see the [third-party notices](third_party/libebur128/THIRD_PARTY_NOTICES.txt).
OBS Studio, Qt, and separately installed companion plugins retain their own
licenses. This license does not imply endorsement by their maintainers.

### Surface textures

In OBS Settings → Aftermarket → Appearance, the Surface textures editor
appears when the applied theme declares compatible surface slots and local
validated SVG tiles exist. Each role can inherit the theme, explicitly
disable its texture, or use up to three ordered layers with independent
pattern, strength (0–300%), scale (25–200%), quarter-turn rotation and ink.
The editor stages changes until native Apply/OK, and previews the actual
composed tile. Overrides persist by role across compatible palettes.

Themes opt in with a comment immediately before a background-image
declaration, e.g. `/* aftermarket-surface:workspace */ background-image: ...;`.
Aftermarket discovers these markers in the resolved Qt stylesheet and
validated SVGs in the theme search path's patterns directory. It replaces
only the marked image values in memory, using cached local PNG tiles;
it never rewrites theme files or requires Colorway. Inherit, safe mode,
unsupported theme switches and unload restore native appearance. Layers
must form a seamless repeating tile within 512×512 pixels. Imported SVGs
must be static single-ink shapes with explicit inherited fill alpha;
external resources, scripts, filters and arbitrary CSS are rejected.
