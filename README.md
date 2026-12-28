# Aftermarket

**Beyond factory spec.**

A native runtime UI modification engine for OBS Studio. Customize how OBS
looks, moves, and feels without replacing its native controls, forking OBS,
or changing the video compositor. Aftermarket complements Colorway:
the theme supplies the visual identity, and Aftermarket extends interaction,
layout, and presentation.

**[Visit the Aftermarket site](https://myrqyry.github.io/aftermarket/)**

![Aftermarket in an OBS workspace with separately installed companion plugins](docs/screenshots/2026-11-30/workspace-overview.png)

*OBS 32.2.0 with Colorway Neumorphic Rosé Pine Love and Bricolage Grotesque. The render-lag indicator reflects the isolated software-rendered capture environment.*

| Native mixer, reimagined | AudioBus — native tracks |
| :---: | :---: |
| ![Rotary gain, pan and sync](docs/screenshots/2026-11-30/mixer-rotary.png) | ![Native OBS track routing, cropped above optional device destinations](docs/screenshots/2026-11-30/audiobus-tracks.png) |

[Browse the November 30 screenshot gallery](docs/screenshots/2026-11-30/README.md).

[Getting started](#getting-started) · [Audio and routing](#audio-and-routing) · [Workspace](#workspace) · [Sources and navigation](#sources-and-navigation) · [Filter graph](#native-filter-graph) · [Menus](#menus) · [Appearance and motion](#appearance-and-motion) · [Install](#install-locally-linux) · [User guide](docs/user-guide.md)

> **Development preview.** Linux/X11, OBS 32.2.0 and Qt 6.4.2 are the
> locally exercised runtime target. No public binary release is established.
> [CI build results](https://github.com/myrqyry/aftermarket/actions/runs/47220549949) · [Install locally](#install-locally-linux)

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

| Routing options | Output loudness options |
| :---: | :---: |
| ![AudioBus titlebar menu](docs/screenshots/2026-11-30/audiobus-options.png) | ![Loudness track, target and history controls](docs/screenshots/2026-11-30/loudness-options.png) |

[Native monitoring mode example](docs/screenshots/readme/audiohub-monitor-menu.webp).

### Mixer controls

Keep the familiar native mixer or customize selected channels:

- Rotary gain controls with optional integrated peak rings.
- Per-source audio-reactive gradient faders and native meter color modulation.
- Compact Pan and Sync controls that operate native OBS source properties.
- Channel widths independent of source-name length, with readable labels.
- Compact rotary mixer channels in both orientations: native dB value below gain, orientation-aware control pairs spaced to the gain face (left/right in stacked channels, above/below in side-by-side channels), title state styling and a right-aligned three-dot source menu in the header. Pan and sync use 32px theme-aware single-scale faces (no center pointer on sync; **PAN** and **ms** micro-labels; the inline offset label reads **Sync**) and the gain knob’s relative drag direction. Endless relative sync encoder (Shift for fine adjustment); right-click for exact milliseconds. Double-click any mixer knob to reset (gain 0 dB, pan center, sync 0 ms); reset actions are also available in the knob context menus.
- Responsive mixer grid: up to four columns for horizontal-fader rows, and automatic wrapping of compact side-by-side rotary strips when all rows fit. Auto mixer grid toggle in the title menu.
- Persistent channel order: unlock in the mixer title menu, drag source names,
  then lock again. AudioBus follows the same saved order. Optionally remember
  independent channel arrangements for each Program scene; uncustomized scenes
  inherit the global order.

| Horizontal rotary controls | Native gradient faders |
| :---: | :---: |
| ![Rotary mixer in alternate orientation](docs/screenshots/2026-11-30/mixer-horizontal.png) | ![Native faders and meters with gradient tracks](docs/screenshots/2026-11-30/mixer-faders.png) |

[Four-column rotary grid](docs/screenshots/readme/mixer-rotary-grid.png) · [Wrapped rotary channels](docs/screenshots/readme/mixer-rotary-columns.png) · [Exact sync entry](docs/screenshots/2026-11-30/precise-sync.png).

To adjust sync, drag up/right or down/left, or scroll (10 ms per pixel of combined drag or wheel detent), hold Shift for 1 ms, or right-click for exact entry. The indicator turns continuously; the actual offset is clamped, not wrapped.

**Mixer groups:** create named groups per scene collection using native source identities. Mute, unmute, or adjust relative gain in 3 dB steps from the mixer menu or Command Center. Group actions and coalesced pan/sync gestures support native OBS Undo/Redo; stale source or collection state prevents unsafe replay. Groups are discrete actions, not continuously linked faders.

| Group membership | Group commands |
| :---: | :---: |
| ![Program mix group containing Music and Voice](docs/screenshots/2026-11-30/mixer-group-editor.png) | ![Command Center offers native group actions](docs/screenshots/2026-11-30/group-command.png) |

**Optional independent device sends:** install [Exeldro's Audio Monitor](https://obsproject.com/forum/resources/audio-monitor.1186/) to expose playback devices below the native track nodes. Drag a source to a device; right-click its wire for independent mute, gain, pan and delay. Choose visible destinations from the mixer title menu. Existing Audio Monitor filters are not taken over by Aftermarket. Without the plugin, the native graph works normally.

The mixer still belongs to OBS. AudioBus does not implement a second audio engine or DSP graph; optional device sends use the Audio Monitor plugin's own filters. [Detailed mixer guide](docs/user-guide.md#mixer-and-audiobus).

## Workspace

The main **Tools → Aftermarket → Workspace** window contains seven tabs:
Menus & widgets, Mixer, Gradients, Panels, Action strip, Dock layouts and
Cue Deck. Quick Find, Command Center and Emergency restore are the other Tools
commands. Routine preferences remain in OBS Settings, which also offers **Open Workspace…**. The Workspace header points global preferences to OBS Settings and uses compact native sections, a plain theme-palette surface, context-specific controls, searchable mixer sources, and a two-pane cue-step preview.

### Docks and layouts

**Tabs in titlebar** replaces duplicate titles in supported native tab groups
with their existing tabs at the top. Tabs inherit the dock font, theme-aware
icons and optional gradient fill/accent. The active tab has its own subtle
three-dot menu without moving the label or selecting the tab; right-click
also works. Disable the option in the dock menu to restore ordinary titles. Floating
and ungrouped docks recover their native titlebar. Custom title widgets
and vertical tab layouts retain the ordinary layout.

| Native titlebar tabs | Optional hover-only overflow |
| :---: | :---: |
| ![Scenes and Sources tabs with theme-aware icons](docs/screenshots/readme/aftermarket-title-tabs-icons-dark.png) | ![Overflow on an inactive tab](docs/screenshots/readme/aftermarket-tab-hover-overflow-dark.png) |
| ![Light theme titlebar tabs](docs/screenshots/readme/aftermarket-title-tabs-icons-light.png) | ![Light theme hover menu button](docs/screenshots/readme/aftermarket-tab-hover-overflow-light.png) |


Native dock titles get theme-aware icons and compact three-dot menus for
supported collapse, float, close, and per-dock dimension settings. Set a width
and height or lock either axis independently, respecting the content minimum.
Roll up a dock without
destroying its contents. Keep the preview fixed or make it a movable native
dock. Responsive Studio Mode works in either position.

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

| Dock sizing and locking | Saved dock arrangements |
| :---: | :---: |
| ![Independent width and height locks](docs/screenshots/2026-11-30/dock-dimensions.png) | ![Two saved demo arrangements](docs/screenshots/2026-11-30/dock-layouts.png) |

![Named workspace recovery checkpoint](docs/screenshots/2026-11-30/checkpoints.png)

![Floating Studio Mode with native Preview and Program](docs/screenshots/2026-11-30/studio-floating.png)

Turn on OBS Studio Mode to show the Studio toolbar above the preview, whether
it is fixed or docked. It offers Auto, Both, Program, Preview and PiP.
Wide layouts pair the two native monitors with a full-width transition strip,
role markers and an accessible native T-bar. PiP gives Preview the main
editing area and overlays a movable smaller Program monitor; motion can
shrink Program into the inset. These arrangements affect local monitors,
not the broadcast. Saved dock layouts include the display preference.

[Compact stacked Studio Mode example](docs/screenshots/readme/studio-compact.png) · [Studio layout controls](docs/user-guide.md#responsive-studio-mode).

### Action Strip

Put useful controls in the existing menu bar: OBS and plugin hotkeys,
dock show/hide buttons, live status, saved dock layouts, Cue Deck sequences, and Quick Find.
Reorder them directly or use the editor. Extra items move to overflow instead
of being clipped. The optional hamburger menu frees additional space.

![Action Strip in the native menu bar](docs/screenshots/2026-11-30/action-strip-live.png)

![Action Strip editor with dock toggles, Quick Find and status items](docs/screenshots/2026-11-30/action-strip-editor.png)

[Workspace guide](docs/user-guide.md#workspace-and-dock-controls) ·
[Dock layouts reference](docs/dock-layouts.md)

### Preview drawing and telestration

The native source toolbar sits above the preview. Drawing tools use familiar paint icons in one compact row; hover for tool names. Private/Live is a connected layer toggle. On air is disabled while editing Private and preserves live output state across layer switches. Selecting Live prepares the live layer off air (**LIVE (OFF AIR)**); click **On air** to publish it. Use Region, Arrow or Ink for Private annotations, or switch to Live and **On air** for audience-visible ink. Pick samples the current video color; Undo and Clear affect only the selected layer. Drawing requires a fitted, unlocked X11 preview; Live and pixel sampling require ordinary (non-Studio-Mode) preview. Edit or Escape returns to native editing without clearing committed marks or changing live output. Changing scenes or hiding the native toolbar clears the marks. Soma annotation handoff is not implemented. See [preview controls](docs/user-guide.md#dockable-video-preview).

### Cue Deck

Use **Tools → Aftermarket → Workspace → Cue Deck** to create named sequences of saved
dock-layout changes, native OBS or plugin hotkeys, and timed waits. Reorder
steps, run or stop a cue, and optionally pin it to the Action Strip.
Existing plugin hotkeys—including Exeldro Move actions when registered by
OBS—can be used without replacing their effects. Cue Deck checks for missing
actions before running, and runs only when you explicitly invoke a cue. Hotkey
actions themselves can change what's on air.

![Cue Deck with a saved layout action and timed wait](docs/screenshots/2026-11-30/cue-deck.png)

[See Cue Deck instructions](docs/user-guide.md#cue-deck)

**Rhythm cue triggers:** When the JKPS module is loaded or saved trigger
configuration exists, **Tools → Aftermarket → Rhythm Cue Triggers…** (also
searchable in the Command Center) appears; it stays hidden otherwise without
JKPS or saved rules. Assign saved Cue Deck sequences to game states and
rulesets, then explicitly enable the table for the current scene
collection. An exact ruleset match overrides Any mode. The trigger
does not start another sequence while the deck is busy, does not fire
on telemetry loss or repeated states, and respects Aftermarket safe
mode and Studio Mode. JKPS may run in monitoring-only mode, so its own
scene switching need not be enabled.


## Sources and navigation

### Compact Add Source

On compatible OBS 32.2 installations, replace the oversized source chooser's
layout with a compact panel beside Sources.

- **Add new:** click a source type once to create it and open OBS Properties.
- **Add existing:** browse compact source thumbnails, filter by type and
  source name, select a result, and use OBS's native Add existing action. When Unscene provides cached source snapshots, the picker prefers them; otherwise it uses native OBS thumbnails.

Both modes share the native visibility option. OBS retains source identity,
creation, selection, undo, and Properties. The original standalone chooser
remains available in Settings.

| Add new | Add existing |
| :---: | :---: |
| ![Compact frameless native source type picker](docs/screenshots/2026-11-30/add-new.png) | ![Existing source picker with type and name filters](docs/screenshots/2026-11-30/add-existing.png) |

### OBS-wide MIDI control (Linux)

Open **Tools → Aftermarket → MIDI Control…** to select an ALSA sequencer
controller, learn native OBS hotkeys and mixer volume/mute controls, and
optionally route unmapped musical MIDI to a HyperDSP MIDI Instrument /
Chip Lab or Sound Pad source. No separate MIDI patchbay or MIDI-NG installation is
required. Device connections recover by unique client/port names;
mappings are saved per scene collection. See the
[MIDI control guide](docs/user-guide.md#obs-wide-midi-control).

### Command Center and Source Inspector

The centered menu-strip field opens a keyboard-navigable command palette.
Typing without a prefix searches sources, scenes, filters, Aftermarket
commands and registered OBS hotkeys together, grouped under labeled,
non-selectable section headers. Use `@` to narrow to sources, scenes and
filters, or `/` to narrow to Aftermarket commands and registered OBS hotkeys.
When an unprefixed search finds commands but no sources, Tab prefixes the
query with `/`. Hotkeys require explicit confirmation. Source
results pin the optional native Source Inspector dock without changing scenes.
Select a search result and press **Shift+Enter** or **View source properties (read-only)**
to see its declared OBS setting IDs, types and scalar values without editing it.
Open **Docks → Source Inspector** to follow source selection, edit the scene-item
transform with Apply/Discard, save/load named transform presets, add/search/toggle/reorder/remove
filters and check scene references, or open native Properties and Filters.
Transform loads and filter edits participate in OBS Edit → Undo/Redo.
Attached filter results expose supported native actions and read-only property inspection.
With the optional atkAudio plugin installed, Command Center also opens supported
attached-filter editors by exact instance; see the [user guide](docs/user-guide.md).
Aftermarket does not host or replace the external audio engine.

| Command Center | Source Inspector |
| :---: | :---: |
| ![Search a source and its attached filters](docs/screenshots/2026-11-30/command-center.png) | ![Source Inspector with native filter controls](docs/screenshots/2026-11-30/source-inspector.png) |

![Read-only native filter property schema](docs/screenshots/2026-11-30/property-schema.png)

[Command center guide](docs/user-guide.md#command-center-and-source-inspector).

### Native filter graph

Right-click any supported source in OBS, choose **Filters**, then click
the **Graph** icon in the upper-right corner (hover for its tooltip). This is an alternate view inside
the native dialog, not a new dock or a replacement for OBS's filter engine.
**List** restores the original editor, preview, presets and Defaults.
The optional Source Inspector also offers the same graph canvas.

![Native OBS Filters graph with compact circular toolbar, contrasting cards and minimap](docs/screenshots/2026-12-15/native-graph-minimap.png)

*Actual isolated OBS 32.2.0 session with Color Correction fixtures, one bypassed. The native-theme toolbar, contrasting node surfaces, colored headers and typed sockets remain usable independently of native processing order.*

[Current graph captures](docs/screenshots/2026-12-15/README.md) · [Earlier Colorway light and custom accent examples](docs/screenshots/2026-12-03/README.md).

- Edit visible scalar, native slider, fixed-choice, color/alpha, multiline text, file,
  directory and font properties directly on the node. Supported native action
  buttons invoke their original callbacks; URL actions remain in List mode.
  Compact label/control rows preserve native bounds and precise input. Unsupported or
  complex properties remain in the full native editor; click
  **Native Filters…** on a node to open its selected filter in List mode.
- Add a compatible registered filter, remove a selected filter with
  confirmation, or toggle bypass. Drag node titles or grips, or connect matching
  ports to reorder the native chain. Audio/video sockets follow the
  actual capabilities of each filter; incompatible targets dim during
  wire dragging.
- Right-click empty canvas for a searchable compatible-filter picker or
  Fit entire graph. Right-click a node title for focus, native properties
  and confirmed removal. The native Add filter button uses the same picker.
- Choose **View → Show minimap** (or use the canvas context menu) for a
  clickable, draggable overview. Assign a local node accent from the title
  context menu; colors persist across orientations without changing native
  filter settings or socket types.
- The compact horizontally scrollable toolbar keeps centered toolbar zoom,
  cursor-anchored wheel zoom, the clickable zoom percentage, Fit all and the
  List/Graph switch; native Filters also keeps Add filter. A labeled **View**
  menu holds Fit node, Focus selected filter, Horizontal flow, Free placement,
  Tidy, Reset layout, Compact overview, Show minimap, Reload settings and
  Remove selected filter (native Filters).
  Drag empty space or middle-drag to pan even at overview zoom.
  Middle-click a node header to fold its settings; Compact overview offers a
  compact signal-flow view. Below 50%, node bodies and wires remain
  interactive while tiny property editors are protected.
- Horizontal flow and Free placement are the native Filters defaults.
  Free mode moves filter, Input and Output nodes in either axis without
  changing processing order; Tidy repairs overlaps and Reset layout clears saved
  placement. Source Inspector shares positions by source UUID and orientation.
- Video Output nodes in the native Filters dialog reuse the existing OBS
  List preview by default, without additional frame capture. The preview
  suspends during dragging and zooming, then resumes after 180 ms of quiet.
  Source Inspector has an optional bounded, idle-output-only monitor.
- HyperShaderFX texture inputs follow the loaded shader. Compatible
  external video sources bind through the native texture picker.
  HyperDSP standalone modulation routes and existing Effect Builder
  sidechain routes expose audio-peak inputs. Builder edits use its
  validated apply procedure; disconnect removes a Builder route, while
  standalone disconnect clears its source binding only. Compatible Framerot
  Instrument filters expose a purple control input for HyperDSP multiband
  transient contours, independent of native processing order.
- Guarded OBS undo/redo records settings, order and membership changes;
  stale or incompatible edits are refused. Native chain wiring is not
  an arbitrary parallel-processing graph. Sight and Timeline control
  sockets are not yet implemented.

**Tabbed Properties / Filters** is optional under Settings → Aftermarket →
Panels. It switches between the native editors for the same source at the
same window position, retaining native Save / Discard / Cancel and the
Filters List/Graph view. It does not embed two live editing transactions.

[Filter graph walkthrough and limitations](docs/user-guide.md#native-filter-graph).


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

| Edit a contextual note | Native note tooltip |
| :---: | :---: |
| ![Local demo source note editor](docs/screenshots/2026-11-30/note-editor.png) | ![Hover to read a note](docs/screenshots/2026-11-30/note-tooltip.png) |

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

![Quick Find with matching source and attached filters](docs/screenshots/2026-11-30/quick-find.png)

[Source and navigation guide](docs/user-guide.md#sources-and-navigation)

## Menus

Long choice menus use balanced compact columns while keeping every native
action available. The ordinary Source context menu stays a familiar single
column. Popups remain on their invocation monitor; nested menus align to
their triggering row, including on offset dual-monitor layouts.

![Current native source context menu with Aftermarket icons](docs/screenshots/2026-11-30/source-context-menu.png)

[Earlier compact filter submenu example](docs/screenshots/readme/filter-submenu-anchored.webp).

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
- Subtle-at-rest dock overflow buttons, including the Audio Mixer, with optional hover-only concealment; keyboard access and open-menu feedback remain available without shifting titles.
- Theme-aware Settings gear anchored at the far-right edge of the native menu bar, independent of the optional Action Strip and transient health warnings.
- Responsive source/filter property columns (Auto, 1, up to 2, or up to 3), with a preferred column width of 180–420 logical pixels (default 240). Native editor minima govern fit; paths and oversized controls stay full-width. Equivalent settings reloads, value changes and folding retain the existing column plan at the same window width. Horizontal window resizing or preference changes recalculate the arrangement; structural schema changes may require reflow.
- Named source/filter property and whole filter-chain presets directly in the native Defaults/OK/Close footer, with portable JSON import/export.
- Gradient tracks and optional native dock titlebar accents or full-header gradients: Flow, Reverse, Ping-pong, Breathing, Shimmer, Drift, Aurora, Tide, Bloom, Orbit, Nebula, Vortex, Ripple and Static, using one shared palette, loop and clock. Organic styles deform and blend cyclic color bands; spatial styles render radial, spiral and mesh color fields in two dimensions; loop durations extend to 60 seconds, with adjustable 50–400% gradient size, independent 0–300% titlebar intensity (200% full color, above 200% boosted pigment) and 0–100% accent strength. Both strengths default to 100% (the existing appearance); zero restores native surfaces and keeps a functional gain arc. Native meter colors are independent. Optional **Dither gradients** reduces 8-bit banding with stationary physical-pixel ordered or noise patterns and adjustable 0–100% strength and 1–16 physical-pixel cell size and 1–32 color step; off by default.
- Animated menu artwork (soft, pop, spin, fade and lift), dock collapse, and a reversible two-sided perspective flip between Audio Mixer and AudioBus that retraces the last painted frame when interrupted. Aftermarket-owned dock, Studio and Action Strip toggle controls have subtle animated state feedback. Native menu-row accents and dock overflow glyph visibility/opacity also animate. Bounded elapsed-time steps, partial repaint regions, cached audio metadata, hidden-widget skipping and idle timers reduce GUI work; active outputs bypass repeated dock layout resizing. Disable Motion for immediate transitions.

| Alternating scene rows | Alternating source rows |
| :---: | :---: |
| ![Alternating native Scenes row backgrounds](docs/screenshots/2026-11-30/scene-stripes.png) | ![Alternating native Sources row backgrounds](docs/screenshots/2026-11-30/source-stripes.png) |

[Theme-colored transform selection example](docs/screenshots/readme/transform-modern.png).

![Native Color Correction filter in a responsive two-column layout](docs/screenshots/2026-11-30/responsive-filters.png)

![Aligned label and editor columns inside a native property section](docs/screenshots/readme/responsive-section-controls.png)

![Native filter fixture with speech-recognition dropdowns and timing fields in adaptive columns](docs/screenshots/readme/aftermarket-adaptive-filter-columns.png)

The speech-recognition example is a synthetic native filter fixture, not a
running speech model. The section detail is cropped from a real isolated native properties
dialog using a synthetic Camera Controls group, not a physical camera.

**Property presets:** choose a saved preset, Load, Save a new preset, or use
the overflow menu to update, rename, delete, or undo the last load. Presets
are scoped to the exact source/filter type. In Filters, switch to **List** and toggle **Whole filter chain** in the overflow menu to save or replace an ordered chain, including settings and enabled state. Import/export supports both preset scopes. Native Defaults and source
OK/Cancel remain intact. See [property presets](docs/user-guide.md#named-source-and-filter-presets).

![Native filter preset footer with saved Studio accent preset](docs/screenshots/2026-11-30/filter-presets.png)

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

![Native Appearance editor with custom texture layers](docs/screenshots/2026-11-30/surface-textures.png)

### Soft Touch material

With a generated [Colorway Soft Touch style](https://github.com/myrqyry/colorway/blob/main/docs/SOFT_TOUCH.md)
selected, Aftermarket adds sculpted rotary gain, pan and sync faces, recessed
pressed/checked controls and softly illuminated header and toggle buttons.
Ordinary themes retain their existing rendering. The opt-in painter uses
the active palette and existing motion path; no additional animation timer
or graphics-effect widget is introduced.

![Soft Touch rotary detail in Rosé Pine](docs/screenshots/readme/soft-touch-rotary-detail.png)

[Appearance and motion guide](docs/user-guide.md#appearance-and-motion)

### Production output monitor
Open Command Center and search for **Production output monitor**. The
read-only monitor inventories OBS outputs, associated canvases and encoders,
with throughput, dropped-frame deltas and bounded recent history. It does not
start or stop outputs. **Switch workspace: …** restores an existing named
dock layout; **Undo workspace switch** reverses that action when available.
The native Linux build and 53 tests passed at the implementation checkpoint;
live-output and full desktop qualification remain outstanding.

### Plugin diagnostics

Open **Tools → Aftermarket → Plugin diagnostics** for a read-only,
modeless dashboard of compatible plugin instances. Manual refresh is the
default; **Live (1 s)** samples only while the dashboard is open. Copy a
report to inspect lifetime counters and changes since the previous sample.

Renderloom cache hits and logical budget, Sight capture work and Longpipe
CPU/CUDA warps and reported VRAM admission denials, HyperShaderFX
staging/submission counters and EmuLensFX retained targets are optional
producer metrics. EmuLensFX also reports its owned color-texture byte
gauge when supported. Device-wide dedicated VRAM occupancy is displayed
separately; neither logical bytes nor counters measure total physical GPU
memory or GPU-time savings. Missing telemetry is unavailable, not zero.
Updated Sight and DAC44 producers also expose audio-pressure skips,
pipeline fault counts and classified historical transport errors.
Compatible Sight Cutout producers also expose warp lease retry attempts,
recovered CUDA warps and busy-lease CPU fallback counts.
The dashboard does not change plugin settings, start outputs, or throttle
allocations. See the [diagnostics guide](docs/user-guide.md#plugin-diagnostics)
for the exact producer contracts, lifetime-keyed deltas and qualification
commands. The combined production probe confirmed real telemetry from
all four producers, including the EmuLensFX 512-square texture gauge
(2.1 MiB). Sight and HyperShaderFX do not yet publish owned-texture
bytes under the shared optional memory contract.

### Health and restart

Conditional performance alerts show when OBS detects new frame loss, stream connection problems, sustained CPU/GPU/render pressure or confirmed playback problems in active Streaming Media/Audio sources. Media alerts use optional fresh source telemetry and do not equate decoder stalls with outgoing network problems. The command-field indicator hides after recovery and exposes detailed metrics on demand. It compacts to an icon on narrow launchers and falls back to the status bar when the command field is hidden. Existing status-bar/menu-bar placements remain selectable.

Dedicated VRAM occupancy has its own optional adapter reading (NVML
or Linux DRM dedicated-memory counters). At least 95% occupancy for
three consecutive samples on the same adapter produces an amber advisory,
not a diagnosis of GPU exhaustion. Unsupported readings remain unavailable.

Optional on-air microphone reminders flag muted, enabled and routed global microphone inputs while streaming or unpaused recording. Disabled by default; recording disk thresholds and semantic alert colors are configurable.

Optional Restart OBS command (Tools → Aftermarket, configurable native hotkey, or action-strip button) uses OBS's ordinary close and a separate process that waits for the original instance to exit before relaunching.

## Settings and Workspace

Open **OBS → Settings → Aftermarket** for normal preferences.
Use the native Apply, OK, and Cancel buttons. The six pages are
Appearance, Menus, Mixer, Gradients, Panels, and Action strip. Native palette-aware icons, OBS-style spacing and grouped form controls keep related options together; Gradients separates surfaces, intensity, and palette/animation with an editable preview and color picker.

![Native Appearance settings with performance alerts and textures](docs/screenshots/2026-11-30/settings-appearance.png)

![Gradient settings with independent strengths and live palette preview](docs/screenshots/2026-11-30/settings-gradients.png)

All Aftermarket tools are grouped in a single **Tools → Aftermarket** submenu. For advanced per-target rules, open **Tools → Aftermarket → Workspace**.
Capture an actual menu or widget, browse its native identity, and customize
supported targets. Detailed gradient and mixer editors are available there too.
The Settings page includes **Open Workspace…** to close Settings without
applying staged changes and open the Workspace.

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
The CMake configure step verifies the selected libobs API version against
the tested 32.2/33.0 matrix. User-facing strings are currently English-only;
OBS default-locale loading is not enabled.

## Build and verification

At source checkpoint `51bbe6f`, all eight OBS 32.2.0/33.0.3
platform/SDK jobs passed in [shared run 49093383720](https://github.com/myrqyry/aftermarket/actions/runs/49093383720).
The later [run 49517356517](https://github.com/myrqyry/aftermarket/actions/runs/49517356517)
at `6815779` stopped in macOS ARM64 shared-engine runner setup before
any native target compiled. This is not a native test failure or a
qualification of the later source. See the [CI checkpoint](docs/ci.md#december-15-hosted-and-local-checkpoint).
The December 20 checkpoint `c2dc2a9` passed all eight native caller
jobs and four engine producers in [shared run 50711507499](https://github.com/myrqyry/aftermarket/actions/runs/50711507499);
the collector was skipped. This supersedes the earlier incomplete matrix
for that newer revision, but is not interactive runtime certification.

The local Linux/X11 checkpoint `fc2603e` (OBS 32.2.0 / Qt 6.4.2)
passes **61/61 CTests**, **88/88 native Filters checks** and **113/113
Source Inspector graph checks**. Separate checkpoints qualify optional
source editor tabs, responsive property reloads, Studio PiP and the real
HyperDSP-to-Framerot control route. These exercise isolated native OBS
sessions, not hardware-GPU throughput or all-platform runtime acceptance.
See [CI and package verification](docs/ci.md) for exact checkpoint scopes,
historical results, reproducible probes and known limitations.

The [shared CI workflow](.github/workflows/ci.yml) selects eight OBS
32.2.0 and 33.0.3 build targets: Linux x86-64, Windows x64, macOS Intel
and macOS Apple Silicon. Both Linux legs require at least 50 native CTests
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
- [CI and native development probes](docs/ci.md) — matching SDKs, package checks, local Qt Commander and scoped qualification results.
- [Current graph gallery](docs/screenshots/2026-12-15/README.md) — isolated native graph captures; [December 3 gallery](docs/screenshots/2026-12-03/README.md) preserves the earlier presentation.
- [Graph performance qualification](docs/filter-graph-performance.md) — bounded edit-latency benchmark and runtime caveats.

The primary screenshots were captured November 30, 2026 from the installed Aftermarket module in isolated OBS 32.2.0 using Colorway Neumorphic Rosé Pine Love and Bricolage Grotesque. Demo artwork, audio, notes, presets and cues are local fixtures. Some views are cropped to omit local device names or file-path controls. Earlier native dark/light, grid, synthetic filter and Soft Touch examples remain linked where they demonstrate distinct states. See the [dated gallery](docs/screenshots/2026-11-30/README.md) for additional settings and editors. The project is independent of OBS Studio and does not replace its
theme system or streaming compositor.

## License

Copyright © 2026 myrqyry.

Aftermarket's original software is licensed under the [GNU General Public
License, version 3 or later](LICENSE) (GPL-3.0-or-later). You may use,
modify, and redistribute it under those terms. When distributing binaries,
provide the corresponding source as required by the GPL. The canonical
source repository is https://github.com/myrqyry/aftermarket.

The Diagnostics dashboard's **Historical reports…** dialog reuses the
GPLv3 historical diagnostics SDK maintained in Soma. Select a saved OBS log,
a Windows-format OBS crash report, or a completed recording for local
FFprobe metadata inspection, or explicitly check the native recording
destination. No raw report upload, automatic repair, or recording start.
Only sanitized findings are copyable from this separate dialog. Compatible Pluginarium builds can also open it from their Installed page through the optional `aftermarket-historical-diagnostics-v1` GUI action. The action opens a local review only, with no report payload or repair authority. The action is disabled in safe mode; its review dialog is retired on collection change or teardown. The media
probe requires local FFprobe; it is not playback verification. Text file
and filesystem metadata reads are bounded but synchronous. Linux core dumps
and macOS crash reports are unsupported.

The bundled libebur128 library and its queue header retain their original
MIT and BSD-3-Clause terms; see the [third-party notices](third_party/libebur128/THIRD_PARTY_NOTICES.txt).
Adapted OBS Helper log signatures retain their MIT notice in the same packaged third-party notices.
OBS Studio, Qt, and separately installed companion plugins retain their own
licenses. This license does not imply endorsement by their maintainers.


### Optional HyperDSP surround controls

Audio Mixer overflow → Channel settings → source → Spatial audio lists only
existing HyperDSP Surround filters on that source. Open the exact filter to
choose its mode, drag the spatial position in Immersive mode, trim individual
speakers and inspect recent per-channel sample peaks. The panel follows the
actual OBS 5.1/7.1 layout, uses native settings rather than a second mixer,
and never adds a filter or changes the global layout. Drag edits commit on
release; numeric controls support keyboard input. Unsupported or detached
targets disable edits and stale telemetry clears. Stereo-safe and Immersive
explicitly replace existing non-FL/FR content; use Direct for native surround.


Rhythm trigger usability: mode-specific cells now explicitly distinguish
**Inherit any-mode action** from **Do nothing (override)**. Existing
missing/empty cells retain their inheritance behavior. The table shows
the latest received connection/state and a non-executing preview of the
selected effective action. Missing actions are labeled unavailable.
