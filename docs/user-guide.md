# Aftermarket user guide

[Back to the overview](../README.md) · [Dock layouts reference](dock-layouts.md)

Detailed workflows, configuration, compatibility, and implementation notes for the native OBS interface extensions.

[Setup](#setup-and-configuration) · [Workspace](#workspace-and-dock-controls) · [Sources](#sources-and-navigation) · [Filter graph](#native-filter-graph) · [Mixer and AudioBus](#mixer-and-audiobus) · [Menus and rules](#menus-and-rules) · [Appearance](#appearance-and-motion) · [Recovery and verification](#safety-and-implementation)

## Setup and configuration

### Install locally (Linux)

Requires the matching libobs and OBS frontend API development packages, Qt 6 Widgets and SVG, CMake and a C++17 compiler. Use the CMake package for the libobs actually loaded by the installed OBS executable.

```sh
cmake -S . -B build -G Ninja -Dlibobs_DIR=/usr/local/lib/cmake/libobs -Dobs-frontend-api_DIR=/usr/local/lib/cmake/obs-frontend-api
cmake --build build
ctest --test-dir build --output-on-failure
./scripts/install.sh
```

Restart OBS (or open it if closed). The module creates its rules file at
`~/.config/obs-studio/plugin_config/aftermarket/rules.json` by default.
If XDG_CONFIG_HOME is set, use that configuration root.

Rules are cached in memory. Configuration lookups check file metadata and
avoid rereading unchanged contents; filesystem notifications trigger a
debounced reload. A periodic metadata/watch recovery check runs every
second, and a content verification is due after five seconds, even without
a menu opening. Invalid or temporarily missing files retain the last valid
configuration. Settings mutations validate fresh disk contents and compare
them again before an atomic save; they do not overwrite malformed JSON.
The compare-and-save sequence is not a filesystem-wide lock against
uncooperative external editors.

### Upgrading from obs-ui-augment

Close OBS before launching the new version. The Linux installer preserves the
previous plugin under the user data directory's aftermarket/rollback folder,
outside the active plugin search path. When the renamed module first loads,
it moves the complete legacy configuration directory to plugin_config/aftermarket,
preserving all files including safe-mode.flag. If both directories contain data,
the plugin refuses to start rather than overwrite either one. Back up and resolve
the conflict manually. For a manual package upgrade, remove the old plugin
from OBS's search path before installing the new module.

For rollback, close OBS, remove the new module from the search path, restore
the previous package from the rollback directory, and move the current config
directory back to obs-ui-augment (do not overwrite an existing directory).

### Optional companion plugins

Aftermarket works without third-party plugins. For optional integrations,
install Audio Monitor 0.10.1, Scene Collection Manager 0.1.2, Source Dock
0.5.1 (or the compatible workspace-api fork), and Frame Interleave Filter
0.2.0 from their upstream releases where available. These versions were
exercised with OBS 32.2.0 on Linux. The Source Dock fork requires its own
build and replaces the stock Source Dock module, not a second copy; back
up the stock binary outside the OBS plugin directory. Its versioned API
and preview properties are optional capabilities, detected at runtime.
Aftermarket's installer does not download companion plugins. The native filter graph works without companion plugins; optional HyperShaderFX, HyperDSP and compatible Framerot sockets appear only for supported filter instances and their declared inputs.

### Optional Colorway plugin icons

Install a current [Colorway theme package](https://github.com/myrqyry/colorway)
with its complete `icons/colorway/plugins/` directory and registry in the
OBS theme search path. Aftermarket detects the registry automatically; there
is no separate icon-pack toggle or required third-party plugin.

Registered source and filter types receive custom icons in Add Source,
Source Inspector, Quick Find, and the native Sources and Filters lists.
Registered dock IDs and the verified SourceDock and QuickAccessDock content
classes receive matching dock-header icons. Existing source thumbnails are
preserved. Artwork without a verified binding, missing assets, and unknown
types fall back to native or generic icons.

The shared renderer recolors the monochrome SVG artwork to the widget's
Qt foreground, highlighted text and disabled text roles. Palette changes
refresh existing decorations without rebuilding the list, changing selection
or editing filters. Opacity and display scaling are retained. Colorway's
packaged light and dark SVGs remain unchanged and usable without Aftermarket.
Other native QSS/MingCute icons and arbitrary plugin-owned controls are not
retinted by this integration. Transition and Tools-menu icon bindings are
not supported by this registry consumer yet.

Verified on OBS 32.2.0 with Gruvbox and Rosé Pine Dawn, including live
palette changes in native source and filter rows. The actual Appearance
theme-picker workflow and other platforms have not been separately tested.

### Settings inside OBS

Open **OBS → Settings → Aftermarket** from OBS's normal Settings dialog.
Aftermarket has its own **native Settings sidebar entry** after Advanced,
not an extra dock menu, a Tools-menu shortcut, or another floating Settings
window. It groups interface preferences into **Appearance, Menus, Mixer, Gradients,
Panels, and Action strip**. The app-wide **Long text** option lives under
**Appearance → At end / In middle**; it no longer appears in every dock's
three-dot menu.

Under **Panels → Dock controls**, **Show dock overflow menu only on hover** is off by default: the three-dot overflow glyph remains subtly visible at rest so dock controls are discoverable. Enable it and Apply to conceal the glyph until hover; hovering, keyboard focus and an open menu always reveal it fully. The setting applies to ordinary dock headers, the mixer title overflow and the active tab of tabified docks. Native fallback controls are unchanged. The preference persists in dock-title-settings.ini.


The options are staged until you click OBS's existing **Apply** or **OK**
button. **Cancel discards unapplied Aftermarket changes**, using the same
native Settings controls as other OBS pages, with a dedicated control-panel glyph and palette-aware category icons. Native grouped sections, aligned form fields, and separate Mixer and Gradients tabs reduce scrolling. The Gradients tab provides a static draft palette preview, **Add color…**, and **Use theme**; editing it does not change the live mixer until Apply or OK. The first picked custom color is paired with the active theme accent to make a valid two-color palette. Source names, mixer routing,
and unrelated OBS settings are preserved. Advanced target-specific tools
remain in the Workspace; the regular preferences now have their own home.

In **Mixer**, enable gain knobs and use **Select sources…** to choose all current/future mixer sources or a searchable checklist of exact names. Refresh the list or add offline names; commas and semicolons are part of names, not separators. The read-only summary is not an editable list. The picker’s OK updates only the Settings draft; Cancel in the picker retains the previous selection, and native Apply/OK commits the draft.


![Aftermarket entry in the real OBS Settings sidebar, with global Appearance preferences](screenshots/readme/aftermarket-obs-settings.webp)

![Grouped mixer controls inside OBS Settings Aftermarket](screenshots/readme/aftermarket-settings-mixer.webp)

![Dedicated gradient settings with the live draft palette preview](screenshots/readme/aftermarket-settings-gradients.webp)

### Unified Workspace

The native Tools menu has one Aftermarket submenu: Workspace, Find Sources, Command Center, and Emergency restore. The Workspace contains Menus & widgets, Mixer, Gradients, Panels, Action strip, Dock layouts, and Cue Deck tabs. In emergency safe mode only Resume UI customizations is visible. Open **Tools → Aftermarket → Workspace** for advanced per-target editing and
richer visual editors. The Workspace header identifies it as interactive authoring tools and points global preferences to OBS Settings → Aftermarket. The Workspace uses the active theme palette without patterned chrome, compact native sections and contextual toolbar/Apply controls. Dense pages scroll at smaller window sizes while their primary actions stay reachable. The **OBS Settings…** button on Menus & widgets, Mixer, Gradients, Panels and Action strip opens the corresponding category of the native Aftermarket Settings page. Native Apply/OK/Cancel rules remain intact; navigating does not apply or discard a Workspace draft. Clean Mixer/Gradients controls reload saved preferences on return; a pending draft retains its baseline and must still be applied or explicitly reloaded. Workspace keeps the interactive mixer/gradient editors. Motion and compact-menu toolbar preferences save immediately (as their tooltips explain) and are independent of the mixer/gradient Apply changes transaction. The button is absent on Dock layouts and Cue Deck, which are Workspace-specific editors. Settings also offers **Open Workspace…** to close Settings without applying staged changes and open the advanced Workspace tools. Modern transform styling lives in **OBS Settings → Aftermarket → Appearance**. Its specialized pages remain available for:

- **Menus & widgets:** Pick target with an adjustable 2–10 second delay,
  open a context menu and hover an action. A non-interactive countdown banner
  remains visible while Workspace is hidden. Press Escape while OBS has
  keyboard focus to cancel and return without replacing the previous target.
  Filter captured labels, see saved
  icon previews, choose an icon/color/animation and save a rule. Technical
  geometry, ancestry and generated JSON are available through Show technical
  details in the scrolling rule editor; Save rule, Reset to default and Copy JSON remain outside that scroll area. Ordinary widget capture remains read-only.
- **Mixer:** choose all current/future mixer sources or check individual
  live source names. Filter by name without changing checked sources. Refresh the actual mixer list or add an exact offline
  name, including names containing semicolons. Select knobs, integrated
  peak meters, per-source reactive gradients or native meter color pulses.
  Picking a mixer widget opens this page at its source, without changing it.
- **Gradients:** enable track categories, select theme palette or enter
  custom colors, add colors with the native color picker, preview the
  sequence and adjust loop duration. The draft preview shares the same theme-aware renderer as native Settings; the first picked color is paired with the theme accent. Use theme clears custom colors.
- **Panels:** collapse/expand eligible native docks, refresh the list or
  expand all. Optionally move the existing OBS preview and its source toolbar
  into a movable, floatable, closable native dock, or restore it to the center.
  Enable **Collapsible source / filter property groups** to add independent
  fold arrows to ordinary grouped OBS settings, preserving their live controls.
  Toggle **AudioBus routing view (Audio Mixer)** to add a flip button to
  OBS's real Audio Mixer dock. **Alternating list backgrounds** adds separate
  Scenes and Sources switches with native-theme or custom row colors. The
  native Settings Panels page also exposes global property layout preferences.

- **Action strip:** show or hide the strip, review configured buttons and open its editor.
- **Dock layouts:** manage saved arrangements, undo a switch and open workspace checkpoints.
- **Cue Deck:** create, edit, run and stop named sequences of native actions, with a numbered, scrollable step preview beside the selected saved cue.

![Menu rule editor with a captured native File menu](screenshots/readme/workspace-menus.png)

![Mixer page in OBS](screenshots/readme/workspace-mixer.png)

![Gradient page in OBS](screenshots/readme/workspace-gradients.png)

![Panels page in OBS](screenshots/readme/workspace-panels.png)

### Dock tabs in the titlebar

Tabified dock groups use their original Qt tab strip at the top of the
group, in place of the duplicate native dock title. The active tab has a three-dot dock options button (subtly visible at rest, or revealed on hover when hover-only overflow is enabled), or right-click it for
the same dock options (including the mixer's specialized options), or toggle
**Tabs in titlebar** to return to the ordinary layout. The preference is
remembered. Floating or ungrouped docks regain their regular titlebar.
The native tabs, selection, order and dock capabilities are preserved. The titlebar tabs inherit native dock-title typography, including theme font scaling, and use the optional full dock-header gradient with the shared motion clock. Selected title tabs have no underline; a short selected-face highlight replaces the traveling underline on switches when Motion is enabled. Titlebar tabs also reuse the ordinary dock glyphs, including Colorway plugin glyphs, at 14 logical pixels. Existing native icons take precedence. Regular application tabs are unaffected.
Custom titlebars, vertical tab layouts and unrecognized native tab
implementations fall back to the existing dock layout. Qt places tabs
per dock area, so other groups in the same area may also move to the top.

### Responsive source and filter properties

In OBS Settings → Aftermarket → Panels, choose **Source / filter settings**.
Auto (default) uses one column in narrow property panes and up to two or
three when about 480 or 720 logical pixels of usable width are available.
**Preferred column width** (180–420 logical pixels, default 240) controls
how early extra columns appear. Lower it for denser layouts; the actual
native editor minimums still determine which rows fit.
The 2/3 column preferences are maximums, not forced widths; 1 column
restores the original form. Sliders, spinboxes, checkboxes, combo boxes and
recognized native color picker rows are packed in original row-major order
when their minimum sizes fit the actual available column width. Auto prefers two wider columns over three narrow ones when this packs more controls. Each compact cell stacks its left-aligned setting name above the full-width
control. Native slider/spinbox pairs remain together; checkbox controls that
already contain their own label remain inline. Equal cell widths keep controls
aligned across columns and separate blocks. Subtle theme-aware horizontal
hairlines separate visual rows within multi-column blocks. Auto and the
two/three-column preferences retain stacked captions even when the pane
narrows to one column. The explicit 1 column (native) mode restores the
original row layout and alignment. Unusually long labels remain full-width
rows rather than squeezing compact fields. Adjacent compact groups can share a row;
each native section independently reflows its internal compact rows using
its own available width, rather than the outer dialog width. File
paths, multiline text, complex controls, and other unrecognized or oversized
rows remain full-width with captions above their controls in adapted modes. Caption-to-control spacing is deliberately tight, with extra separation above the next caption or between packed bands. Stacked Colorway numeric sliders omit redundant vertical padding while preserving the theme's track height and horizontal edge padding. Native layout mode restores the original spacing and local styles. OBS's existing widgets and
callbacks are preserved. Ordinary value changes, scrollbar visibility and
group expansion retain the existing column plan at the same window width.
Equivalent native property rebuilds reuse their previous column plan. A new
or structurally different form is laid out normally; added/removed controls
may necessarily change placement. Resizing the window horizontally or
applying a different column preference recalculates the arrangement. Moving a splitter alone without changing the outer window width does not trigger repacking. This applies to source Properties and Filters
dialogs, not every unrelated OBS settings page. Apply/OK saves the preference
as `propertyColumns` (0 = Auto, 1–3 = maximum columns) and
`propertyColumnWidth` in rules.json.

![Actual native Color Correction controls in three responsive columns](screenshots/readme/responsive-filter-properties.webp)

![Aligned native controls within a responsive property group](screenshots/readme/responsive-section-controls.png)

The second image is a detail crop of a synthetic Camera Controls group in
the native properties dialog, using Colorway Fluffy Dark. No physical
camera was accessed.

Property-group folding is off by default and saved as `collapsiblePropertyGroups` in
`rules.json`. It affects native `OBSPropertiesView` **ordinary QGroupBox sections**
only, not ungrouped filter controls or checkable enable/disable groups. Expanded
content retains the original OBS controls. Collapse snapshots widget visibility
by identity, so resizing or switching column preferences while collapsed
restores the correct fields on expansion or disabling folding. Recognized
native source Properties and unambiguously selected filter dialogs remember
collapsed sections across native editor rebuilds and reopening. Preferences
are stored in `property-sections.ini`, keyed by a hash of the collection
filename, resolved source/filter UUID and type, dialog kind and unique
hierarchical section-title path. Expanding removes that preference; disabling
folding restores native presentation without erasing saved preferences.
Unidentified views, duplicate paths and ambiguous filter selections remain
session-only. OBS does not expose a stable property-group ID on the public
widget, so changed or translated group titles may not recover prior folding.
No settings values are changed by folding. This new presentation store is not
included in existing version-2 workspace checkpoint bundles.

### Named source and filter presets

Native source Properties and Filters dialogs now have a compact preset
strip next to **Defaults**:

- **Presets…** lists names saved for the exact native source/filter type
  and version ID. Source and filter settings are separate.
- **Load** applies the selected preset to the currently edited source
  or filter. Selecting a name alone never changes settings.
- **Save** captures the current properties under a new name. Duplicate or empty names, mismatched import types, existing export files, and library read/write failures have distinct messages. Filter chain preparation and replacement failures identify the failed stage without exposing preset contents.
- The single theme-aware three-dot overflow button opens **Update selected preset…**, **Rename…**,
  **Delete…**, and **Undo last preset load**. Update and delete ask for
  confirmation. Undo is scoped to the same dialog and source identity;
  it refuses to overwrite settings that have changed since the load.

Source Properties uses the original native OK/Cancel behavior: Cancel
restores the settings present at dialog opening, and OK commits edits.
Saved preset files are independent of that dialog transaction. Filter
settings apply live and are saved through OBS; use the footer's own undo
action to revert the last preset load, not a promised native global undo
entry. The native Defaults control is unchanged.

The preset store is `plugin_config/aftermarket/property-presets.json`,
written atomically with owner-only permissions. It contains source settings,
which can include sensitive text, local media paths and credentials; it is
not encrypted. Do not share it without reviewing the contents. Corrupted
preset files are not overwritten. Presets replace the selected object's
user settings, not its name, filters, mixer state or scene transforms.
The footer fails closed for unresolved targets, unsupported dialogs and
deferred-update editors. Transition properties are not supported yet.

Inspired by [CodeYan's Source Defaults](https://obsproject.com/forum/resources/source-defaults.1628/),
which applies a template source's settings to newly created sources. This
named-preset implementation uses native OBS APIs independently, requires
no companion plugin or fork, and does not automatically change new sources.
Automatic defaults are intentionally excluded. No settings are applied merely by creating a source.

#### Whole filter chains

Open the native Filters dialog in **List** mode and toggle **Whole filter chain** in the
preset overflow menu. The same dropdown, Load, Save and management
actions now operate on the entire chain rather than the selected filter.
This mode is available even on sources with no filters. Toggle it off
to return to individual filter presets.

Save captures ordered filter IDs, names, enabled states and user settings.
Load requires explicit confirmation before replacing the target's filters.
Chains can be shared across different parent source types; Aftermarket
checks that every filter type is registered and compatible with the target's
audio/video capabilities before changing the chain. Missing or incompatible
types reject the entire load. New filters receive new identities instead of
copying the source's UUIDs.

**Undo last preset load** restores the previous filter objects (including
their original identities and order) while the same Filters dialog remains
open. It refuses to overwrite subsequent edits to the chain. It is not a
global undo history. The operation uses native filter removal/addition;
it is not an atomic render transaction, and plugin-specific attach/detach
side effects are possible. Preflight cannot verify arbitrary plugin
initialization or external resources. A chain stores settings, not media,
model files, private plugin state, or hotkey bindings. Filters marked
nonduplicable cannot be loaded. No automatic defaults or source creation
hooks are used.

#### Portable presets

Choose **Export selected preset…** or **Import preset…** from the overflow.
The versioned JSON file identifies the preset scope, name and exact
settings payload. Import validates the format and scope, and only adds a
named preset to the library; it never changes the current source or filters.
If a name already exists, choose another name. Export refuses to overwrite
an existing file. Files are written with owner-only permissions on Linux;
they are not encrypted and may contain credentials, private text, local
paths, or source-specific references. Review them before sharing. Filter
chain imports can be stored before their plugins are installed, but cannot
be loaded until the registered filter types are compatible.

Mixer and gradient edits share an explicit Apply changes button; a pending
indicator and Reload saved settings distinguish the draft from applied
settings. No separate editor dialog is needed. Apply preserves unknown
settings and rejects conflicting external changes rather than overwriting
them; an empty individual selection never silently selects all sources.
Motion remains a global immediate toggle. Menu rules still save individually.

Scope a menu rule to its captured menu (default), or uncheck scope to target
the action across menus. Reopen the menu after saving. Existing native icons
require explicit replacement. Reset to default deletes only the identical
selector and leaves broader rules intact. The menu matcher's previous
heuristic and rule precedence are unchanged.

![Menus and widgets tab before target capture](screenshots/readme/workspace-menus.png)

## Workspace and dock controls

**Window and popup placement:** With Aftermarket enabled, ordinary Qt dialogs are checked when shown. Unpositioned dialogs with an existing owner use the owner's monitor; a parentless dialog opened immediately from a visible control can acquire that window as its native transient owner without changing QObject ownership. Explicit window positions, projectors, fullscreen windows and ordinary native menu handling are not overridden. Command Center opens below or above its actual launcher depending on available monitor space; the source picker uses the floating Sources dock's screen, and the theme picker uses its invoking combo box. Platform-native file choosers and windows deliberately positioned by other plugins remain under their own placement policy.

**Dock title icons:** Aftermarket draws small, theme-colored vector symbols **before (to the left of)** the real titles of OBS docks, like icon-and-label entries in OBS's context menus: layered frames for Scenes, linked nodes for Sources, mixer sliders for Audio Mixer, arrows for Transitions, a toggle for Controls, a monitor for Preview, and chat/browser symbols for matching plugin docks. Unrecognized docks get a neutral panel icon. Newly added plugin docks and title changes are picked up automatically. The icons are passive and mouse-transparent; they never replace OBS's native dock buttons or drag behavior. To make left-hand space under Qt themes that ignore title styling offsets, Aftermarket temporarily adds display spacing to the on-screen title, while keeping **Docks menu labels unpadded**. The exact original titles are restored on unload or emergency recovery. Icons use 14px or compact 10px artwork when space allows. In cramped native titles, the visible label can elide so the menu remains clickable while the **full original name stays in OBS's Docks menu**. Floating, vertical-title or custom-title-bar docks retain their own window/title controls rather than being overlaid.

![OBS dock titles with theme-aware icons](screenshots/readme/dock-title-icons.webp)

**Three-dot menus on native dock titles:** Every native-titled OBS or plugin
dock gets a theme-colored vertical ellipsis that remains subtly visible at
rest by default and reaches full opacity on header hover, keyboard focus,
or while its menu is open. Enable **Show dock overflow menu only on hover**
to conceal it at rest. The reserved space and title layout stay unchanged;
the Audio Mixer uses the same reveal behavior.
**Collapse / Expand**, **Pop out**
and **Close** live together in that menu instead of giving Pop out and Close
separate icons in the header. Collapse/Expand still uses the existing Panels
operation and preserves the original dock content. Pop out invokes the dock's
native setFloating(true) action and Close invokes its native close() lifecycle,
without replacing OBS dock identities, toggle actions or the dock's title bar.
These entries have theme-native icons and honor the original Qt feature flags.
OBS deliberately marks its five built-in docks as **not closable**: their Close
entry stays disabled rather than allowing an unsupported action. OBS's
**Lock Docks** also disables the corresponding actions.

**Define and lock dimensions:** In a dock's three-dot menu, choose **Define dock dimensions…**. Enter the total dock width and height in logical pixels, or select **Use current size**. Check Lock width, Lock height, or both to keep those axes fixed. Leaving an axis unchecked requests a one-time size change and leaves it resizable. The dialog displays the current content minimum; values are clamped to native/content bounds. If the content minimum grows, the effective lock can grow with it, and returns toward the saved requested size when content shrinks. Scrollable content retains its native scrolling behavior. Widths/heights shared by dock columns, rows or tab groups are subject to Qt's native layout constraints, so independent sizes may not all be simultaneously feasible. **Unlock dock dimensions** restores the original native bounds. Expand a collapsed dock before defining dimensions; unlock before collapsing so the two features cannot overwrite each other's bounds. Locks persist in dock-title-settings.ini for uniquely named docks, independently of the scene collection; unnamed or ambiguously named docks have session-only settings. Emergency restore/unloading removes Aftermarket's applied constraints without deleting preferences. Floating docks retain their native window title bars; redock to access the three-dot menu.

While a native dock header has a usable Aftermarket overflow, its separate
native Pop out and Close buttons are hidden and the horizontal title space
reclaimed. If the dock is floating, uses a custom/vertical title bar, is
hidden, or has insufficient room for the overflow, its original Qt window
features/buttons are restored. Emergency restore and plugin unloading likewise
restore them. The Audio Mixer uses this **same dock action group** above its
existing mixer-specific menu items (with no duplicate ellipsis). There is no
extra dock or floating toolbar.

![Earlier always-visible overflow buttons on OBS native docks, including a shortened Scene Transitions title](screenshots/readme/dock-all-overflows.webp)

![Native Scenes dock overflow with Collapse, Pop out and Close](screenshots/readme/dock-window-actions.webp)

![Scenes after Collapse; native source contents remain intact](screenshots/readme/dock-collapsed.webp)

![Audio Mixer overflow with Pop out and Close above mixer-specific options](screenshots/readme/mixer-dock-window-actions.webp)

**Text overflow preference:** **OBS Settings → Aftermarket → Appearance → Long text → At end / In middle** sets the preferred ellipsis position. On native Qt lists and tabs, Aftermarket uses their built-in text-elide modes. On OBS's known source-name display labels, middle ellipsis changes only the drawn text, never QLabel::text or its size hint. Aftermarket's own dock titles, AudioBus labels, and submenu-value captions also follow the preference where they own the layout. Full source/model names and the Docks menu remain unchanged. The saved choice is in plugin_config/aftermarket/dock-title-settings.ini.

**Native controls stay native.** Buttons (including OBS's **Filters** and **Properties**), checkboxes, dropdowns, and ordinary labels keep their original Qt/Colorway paintEvent, style sheets, size hints, and text. Aftermarket does not force a custom ellipsis into those widgets: their original theme may clip or elide text according to its own behavior. This intentionally avoids the incorrect Fi…rs / Pro…ies truncation and the shrinking of labels caused by rewriting QLabel::text. Third-party custom-drawn widgets require an explicit, tested adapter rather than a generic application-wide paint interceptor.

![Before and after: native OBS Select color and Stream Suite buttons no longer shorten text when it fits](screenshots/readme/native-control-paint-comparison.webp)

**Same real OBS Sources list, same full names—only the display changes:**

![OBS Sources list before middle truncation](screenshots/readme/app-elision-end.webp)

![OBS Sources list with global middle ellipsis selected](screenshots/readme/app-elision-middle.webp)

![The Scene Transitions dock with a middle ellipsis](screenshots/readme/dock-title-middle.webp)

### Collapsible panels

Middle-click a visible dock's title bar to collapse it to its header. Middle-click
again to expand. Alternatively open **Tools → Aftermarket → Workspace → Panels**, select a
panel, and choose **Collapse / expand**. **Expand all** restores all rolled-up
panels. The original dock and its contents stay alive; this does not close the
dock or delete OBS sources.

| Expanded Sources dock | Collapsed Sources dock |
| --- | --- |
| ![Expanded native Sources dock](screenshots/readme/panel-expanded.png) | ![Sources rolled up to its header](screenshots/readme/panel-collapsed.png) |

The controller temporarily hides dock content and constrains the dock height
to the native header, preserving its width. It asks QMainWindow to redistribute
space and restores the original size constraints and requested dimensions
when expanded. Neighboring dock sizes remain subject to Qt layout negotiation;
pixel-perfect restoration is not guaranteed. Native close/float gestures
are untouched. Floating, tabified and vertical-title docks are excluded from
collapse in this slice. Closing or relocating a collapsed dock restores it.
The collapse state is session-only; no separate collapse settings are persisted.
The controller restores on the main window close event or unload. With Motion enabled, dock height animates over 165 ms; otherwise collapse and expansion are immediate.

Verified in isolated OBS 32.2.0 using Colorway Rosé Pine: Sources collapsed
to a readable title bar at its original column width and expanded to show
the original source list; panel manager collapsed Scenes and Expand all
restored it. Also verified by Qt dock-layout regression tests.

### Dockable video preview

Aftermarket positions the existing native source toolbar above the preview
when its UI is active. Properties, Filters, source-specific controls and the
native context-toolbar visibility action remain OBS-owned. The original
placement returns on Aftermarket UI teardown. The single-row drawing toolbar uses icon-only paint tools with tooltips and accessible names: cursor for Edit (native OBS), rectangle for Region, Arrow, pencil for Ink,
Undo and Clear. Private and Live form a connected layer toggle. On air is disabled in Private; the status still reports any live output. Switching back to Live preserves the existing on-air state. Selecting Live never enables On air automatically: the status reads **LIVE (OFF AIR)** while live ink can be prepared in the preview without reaching program output; click **On air** to publish or hide live ink on program output. Escape returns to native editing. Private marks are
session-only and clear on scene changes or toolbar hiding. Drawing is
currently enabled only on fitted, unlocked X11 previews; the annotations
are not sent to Soma yet. The Private layer is operator-only; select Live to prepare audience-visible ink and use **On air** to hide or restore it.
Undo/Clear affect only the selected layer, and existing marks keep their
colors. **Pick** samples a video pixel; click the swatch to choose a color.
Live ink and video sampling require ordinary (non-Studio-Mode) OBS preview
for now. Edit or Escape returns to native editing, retains both layers, and does not switch live ink off. The Private, Live and On air controls remain directly accessible. Hiding the native toolbar or changing scenes clears both layers. The old drawing expansion preference is no longer used.

The preview normally stays in the center of OBS. To move it into the native
dock system, open **Tools → Aftermarket → Workspace → Panels** and press **Make preview dockable**. The Preview dock can be
dragged between dock areas, floated, resized, or closed just like the other
native OBS docks.

- **Show preview** reopens the dock after you close its window.
- **Restore fixed preview** returns the **same existing** video preview and
  source-control toolbar to OBS's original central area. No duplicate libobs
  display or scene renderer is created.
- If Studio Mode is on, its existing Preview and Program views stay together.
  In narrow docks, they use OBS's portrait stack rather than extending off
  screen. The original direction returns when docking is disabled.
- Floating begins near the previous dock position at a usable size and
  remains freely resizable. Restoring the original preview is also performed
  on normal OBS window close and plugin unload.

| Docked Preview/Program | Floating Preview/Program |
| --- | --- |
| ![Native OBS Preview and Program workspace inside a movable dock](screenshots/readme/preview-docked.png) | ![Same OBS preview workspace floating as an independent window](screenshots/readme/preview-floating.png) |

### Responsive Studio Mode

A small **Studio** toolbar appears above the native preview when OBS Studio
Mode is active. It works with the fixed preview as well as a docked or
floating preview. It provides five display choices:

- **Auto:** side-by-side Preview/Program in wide preview areas (at least ~900 logical
  pixels), stacked in medium areas, and Program focus in very small areas
  (under ~430 pixels wide or 380 pixels high).
- **Both:** keep the real Preview and Program surfaces visible; in a narrow
  preview area, Program receives slightly more of the available height.
- **Program / Preview:** focus that one original OBS display without replacing
  its renderer. Switch back to Both or Auto any time.
- **PiP:** use the full Preview editing canvas with a smaller Program
  monitor above it. When layout motion is enabled, entering PiP shrinks
  the existing Program display into the inset, revealing Preview behind
  it. Drag the Program title to reposition the inset; it stays within
  Preview when the preview area resizes. This is a local monitor arrangement,
  not a picture-in-picture source in the broadcast. Aftermarket remembers
  the inset position as a fraction of the Preview canvas, so it stays
  in the same relative spot when you reopen OBS or resize the window.
  Both displays and all transition controls remain native OBS widgets.
- **Transition strip:** the *original OBS control widget* is a compact horizontal,
  scrollable bar in both layouts. It sits between the stacked displays in narrow
  areas and spans the full width below both displays in wide areas. The chevrons reveal the remaining
  native quick-transition buttons and T-bar; their original click handlers
  and sliders are not proxied or replaced.

In the wide layout, green Preview and red Program markers identify the two
monitor roles without indicating whether streaming or recording is active.
The original OBS horizontal T-bar expands to at least 220 logical pixels
when present, and takes available room in the transition strip. **Fader**
in the Studio toolbar scrolls to the existing T-bar without changing its
value. Quick transitions remain native, including their configuration
menus and hotkeys. The monitor accents and fader sizing are removed when
switching back to the stacked layout. This borrows the monitor and
performance-control arrangement from [Resolume](https://resolume.com/support/en/7.9/layouts)
and [VDMX](https://vdmx.vidvox.net/tutorials/building-a-4-channel-video-mixer-with-vdmx),
not their persistent independent A/B mixing or clip engine.

A wide native source toolbar (especially with drawing controls visible)
can constrain the minimum dock width above the stacked-layout breakpoint.
Use OBS's Source Toolbar visibility toggle if you need a narrower floating
Studio dock. No controls are silently hidden to force the breakpoint.

Program and Preview titles are reduced in the compact layout and their
original font settings return outside the compact layout. Quick transitions
added or removed by OBS update the scrollable width. Switching Studio Mode
off and back on also safely reconstructs the strip.

| Compact dock | Wide floating dock |
| --- | --- |
| ![Aftermarket compact Studio Mode with stacked live displays and horizontally scrollable native transition controls](screenshots/readme/studio-compact.png) | ![Aftermarket side-by-side Studio Mode with a full-width native transition strip beneath both displays](screenshots/readme/studio-wide.png) |

**Docking is opt-in.** Aftermarket remembers the last display choice you
made in the Studio toolbar. Reopening OBS does not turn on Studio Mode
or dock the preview. A saved dock arrangement can override the display
choice for that session without replacing your startup preference.
These controls do not change existing theme files or `rules.json`. The
normal OBS File → Exit path was checked in an isolated
test: the temporary dock was absent from the saved DockState. Native display
rendering, Studio Mode toggling and docking/undocking were exercised in
OBS 32.2.0 on X11. Actual streaming or recording, Wayland, Windows, macOS,
and long-running native-display stress remain unverified. The placement of
other docks may shift while the preview is docked; their identities and
contents are preserved, not their exact pixel geometry.

### Saved dock arrangements

Use **Tools → Aftermarket → Workspace → Dock layouts** to save, rename, update, switch and undo native dock arrangements. Add a saved layout to the Action Strip for one-click switching.

New layouts also save named dock dimension locks and collapsed panels. A
switch releases those constraints before restoring native Qt state, then
restores and persists the saved lock inventory and reapplies collapse state.
Undo switches back to the prior arrangement and constraints. New snapshots
also restore fixed/docked preview and the Auto, Both, Program, Preview or PiP
display preference in either position without toggling native Studio Mode. The original OBS
canvas is reused. Older version-1 rows restore Qt state only; earlier
extended rows without preview metadata do not specify preview behavior.

![Earlier Workspace Dock layouts tab with saved arrangements](screenshots/readme/dock-layouts.webp)

### Source Dock integration

Install [Source Dock](https://obsproject.com/forum/resources/source-dock.1317/) separately.
Use its native Tools → Source Dock manager to create source-specific panels.
Aftermarket recognizes actual Source Dock widgets regardless of their title, uses
a source glyph, and adds **Configure source docks…** to their existing three-dot
menu when the unique localized native Tools action is available. The shortcut
opens the original manager; no third-party widget is replaced. Their native
dock IDs participate in saved dock arrangements and the existing Action Strip
dock selector. Workspace checkpoints include their saved module configuration
inside the native scene JSON.

In Quick Find, select a source or scene and choose **Pin to workspace** to create
a new dedicated Source Dock without switching the active scene. The adapter
resolves the selected source by UUID, chooses a unique dock title, and uses
the installed manager's native Add form, with capability-appropriate preview,
audio, media and scene controls. It does not replace the renderer or mutate
existing docks. Source Dock may omit controls unsupported by the chosen source.
With the workspace-api Source Dock fork, Aftermarket prefers its versioned native creation API and does not open the manager. On stock Source Dock, the adapter checks the known 0.5.1 form structure and the native localized Add
label before creating anything; if incompatible, use the native manager.
Without the optional module, the pin action is hidden. Full workspace restoration is not implemented.

### Independent Source Dock preview refresh

With the workspace-api Source Dock fork installed, open a source dock's
three-dot menu → **Preview refresh**. Select Live, 30, 15, 10, 5, 2 or 1 FPS,
or Freeze frame. Each SDR dock caches and redraws its own viewport; other
displays and Program retain their normal cadence. These settings persist in
the native scene collection and are included in workspace checkpoints.
Non-SDR displays fall back to live rendering. A frozen image is captured
again when the source or cache dimensions change, or when restored from a
saved scene; it is not a saved screenshot. Hiding or collapsing the preview
suspends drawing, releases its showing reference and frees its cache; opening
it restores the saved mode. A frozen preview recaptures after reopening.
The **Controls only** toggle in the dock overflow disables the preview while
keeping the source controls. **Preview refresh → Cached resolution** limits
reduced-rate/frozen previews to a longest edge of 2048, 1280, 640 or 320 pixels
without altering Live or Program. Display presentation still runs at the
usual cadence for visible previews. Stock Source Dock does not expose these
options.

### Off-air frame limiting

Install [Frame Interleave Filter](https://obsproject.com/forum/resources/frame-interleave-filter.1618/)
separately. Right-click an asynchronous video source in Quick Find and choose
**Off-air frame limit…**. Enter the interval in milliseconds (0–1000).
For example, 100 ms targets roughly ten incoming frames per second when OBS
considers the source inactive; 500 ms targets roughly two. The upstream
filter bypasses limiting for active sources. Actual cadence depends on OBS
and source frame timing. This is a source-wide asynchronous frame limit,
not an independent Source Dock refresh rate, decoder throttle or guaranteed
GPU savings. It can affect all previews of that source.

Aftermarket creates a marked native filter only after explicit confirmation,
updates only its own filter, and removes only that filter at zero. Existing
manually configured or duplicate Frame Interleave filters are left untouched.
The action is absent for synchronous sources, scenes, filters and when the
optional backend is unavailable. Native scene saves retain the settings.

### Workspace checkpoints

Open **Tools → Aftermarket → Workspace → Dock layouts → Workspace checkpoints…**.
Create a named checkpoint to request a native OBS save, verify that the current collection
was written, and capture its scene JSON, current native dock state, plus existing
Aftermarket rules, Action Strip, Cue Deck, layout library, mixer ordering, device
visibility, dock title and source picker settings. New version-2 checkpoints
also capture property presets, filter graph layouts, private context notes,
mixer groups, loudness and health settings, and MIDI mappings for the active
collection only. Missing configuration files are recorded rather than invented.
Older version-1 checkpoints remain readable, but do not contain the newer
stores; capture a fresh checkpoint for expanded coverage. These files can
contain private notes, source settings and credentials. Keep them local. The manager keeps up to 32 local, checksum-verified
bundles in `plugin_config/aftermarket/workspace-checkpoints`; it never overwrites an
existing checkpoint. Invalid bundles remain untouched.

**Restore docks only** is a confirmed native layout change, requiring all saved docks.
**Export scene** produces an OBS-importable scene JSON. **Export recovery folder**
exports the scene, captured Aftermarket files, native layout preset and recovery
instructions without overwriting an existing destination. Import scenes through
OBS and recover individual settings only with OBS closed, after backing up the current
configuration. Full live restoration, profile/output settings, media files and
third-party plugin binaries are not included. Scene JSON may contain private source
settings; keep exports local. When [Scene Collection Manager](https://obsproject.com/forum/resources/scene-collection-manager.1434/)
is loaded, the checkpoint dialog offers **Also create a Scene Collection Manager backup**.
This is unchecked by default and invokes the manager's registered backup hotkey only after
the Aftermarket checkpoint is safely saved. Its configured backup folder and retention rules
apply; Aftermarket does not change them. A new backup is reported as verified only when its
scene data matches the saved checkpoint (excluding the manager's timestamp name).
If dispatch or verification fails, the independent workspace checkpoint remains intact.
The adapter conservatively skips collection names whose sanitized filename cannot be matched
to OBS's actual collection file, and avoids known same-second backup filename collisions.
The **Open Scene Collection Manager…** shortcut in Dock Layouts opens the real third-party
manager after closing the layout dialog. No automatic restore hotkeys are invoked.
If the plugin or a unique registered hotkey is unavailable, the associated controls are omitted.

See the [dock layouts reference](dock-layouts.md) for persistence, missing-dock guards and rollback behavior.

### Compact hamburger menu bar

**Tools → Aftermarket → Workspace → Menus & widgets → ☰ Menu bar** replaces OBS's
top-level File/Edit/View/Docks/Profile/Scene Collection/Tools/Help labels
with one hamburger entry, using **the same native Qt menus and actions**.
Click it to access every original submenu, including items registered by other
OBS plugins. The longer category names have room for their submenu arrows.
The existing **Compact menus** checkbox is separate: it controls long popup
layouts, not the top menu bar.

The hamburger mode is **off by default** and saved under
`"hamburgerMenuBar": true` in `rules.json`. Switch it off to restore the
classic menu bar immediately, without restarting OBS. Qt provides an
**Alt+M** shortcut, with the regular native menu/navigation behavior retained;
the shortcut was checked in the Qt regression harness, not in every desktop
window manager. Late plugin-added top-level menus are placed in the hamburger,
and enabling/disabling never duplicates or replaces OBS's actions or submenus.
The remaining menu-bar space can hold the optional Action Strip described below.

![Native OBS menus inside Aftermarket's compact hamburger bar](screenshots/readme/hamburger-menu-bar.webp)

### Menu bar Settings shortcut

The gear at the far-right edge opens the original OBS Settings action. It
uses the current palette, remains available with either the classic or
hamburger menu bar, and stays outside the editable Action Strip. Emergency
restore removes the shortcut along with other Aftermarket UI additions.

### Action Strip

**OBS Settings → Aftermarket → Action strip** controls visibility and
opens the button editor. The **Action strip** tab in Tools → Aftermarket → Workspace also opens the same editor.

![Earlier Action strip tab with configured items](screenshots/readme/workspace-action-strip.webp)

Choose
**Show OBS action strip** to place your configured items at the
right of the *existing* native menu bar, including when the hamburger is off.
It is **off by default** and does not replace OBS's Controls dock, native
menus, hotkeys, scene collection or status bar.

You can configure dock shortcuts even while the strip is hidden. Visibility changes inside the button editor save immediately; native Settings reconciles its visibility checkbox on return without discarding an existing staged preference. Missing hotkeys are disabled both on the strip and in its overflow menu. The Add menu uses descriptive labels. Status readouts, saved layouts and cues use readable names rather than internal keys or UUIDs; duplicate labels receive numbered distinctions. Empty layout/cue lists explain where to create an entry. The shared searchable action picker also serves Cue Deck. Filtering clears unavailable selections, and adding an item does not execute it.

Available items:

- **Status:** REC/stream activity, recording or stream elapsed time, FPS,
  CPU, dropped *stream* frames, missed *render* frames, live recording and
  streaming bitrates. Metrics share one periodic refresh; the stream/record
  clocks follow OBS's frontend start/pause/resume/stop events. If the plugin
  attaches to a session that already started, elapsed time displays
  **--:--** instead of inventing a start time.
- **OBS hotkeys:** Search a grouped list of actual frontend, plugin, source,
  output, encoder and service hotkeys. The persisted identity includes the
  registering owner (source UUID where available), not just the displayed
  name. Missing/ambiguous hotkeys become inactive; they are never reassigned
  to an unrelated source.
- **Native dock buttons:** Show/hide any dock with an identifiable OBS dock ID.
  Buttons show the full native dock name (**Controls**, not `controlsDock`)
  when no custom label has been set; user-defined labels take precedence.
  Checked means visible; the tooltip and accessible name say **Hide Controls**
  or **Show Controls**, as appropriate. Overflow menu entries keep the same
  label, enabled state and checked state. Missing docks stay disabled rather
  than silently toggling a different dock. OBS's dock widgets are not replaced.
- **Saved dock layouts:** switch arrangements by stable saved identity. Missing layouts become inactive.
- **Find sources:** open the Quick Find palette from the strip.
- **Flexible spacers and separators** for arranging groups.

Drag controls to reorder them directly on the strip, or use the editor's
move buttons. Right-click an existing control to rename, move or remove it;
the editor's **Remove** button asks for confirmation before deleting the
selected item.
The bar uses the active OBS Qt palette and existing typefaces, with the same
subtle checkable-button style as other Aftermarket controls. When there is
not enough horizontal room, excess items move to a working **⋯** overflow
menu instead of becoming tiny or cut off.

Its configuration lives in the independently and atomically saved
`plugin_config/aftermarket/action-strip.json`. The emergency shortcut
**Ctrl+Alt+Shift+F12** hides the strip and restores OBS's original menu
corner widget; **Resume UI customizations** recreates it with the same saved
items and enabled preference. Aftermarket also makes bounded attempts to
attach the *existing* optional AudioBus routing view when OBS creates its
dock late, and stops retrying on emergency recovery. It does not copy Timeline's macro data.

![Native OBS Action Strip in Colorway](screenshots/readme/action-strip.webp)

## Sources and navigation

### Cue Deck

When the JKPS module is loaded or saved trigger rules/configuration exist, **Tools → Aftermarket → Rhythm Cue Triggers…** (also searchable in Command Center) appears to map the stable
game-state events published by JKPS to existing saved cues. Without JKPS and without saved trigger configuration, the entry and Command Center command stay hidden. Each row
represents a game state; columns select Any mode or an individual
ruleset. Select No action to leave a cell unbound. The configuration
is saved with the scene collection and disabled by default. Enable
telemetry monitoring in JKPS's Rhythm Scene Director; automatic scene
switching there is optional. A cue must still pass the Cue Deck's
normal target preflight. A running cue is not interrupted by a new
trigger; repeated and disconnected observations do not replay it.


**Tools → Aftermarket → Cue Deck…** opens the existing embedded cue manager directly; the Workspace → Cue Deck tab remains available. Soma can open this same editor through its optional navigation action. Opening it never runs a cue.

![Earlier Cue Deck tab with populated cues](screenshots/readme/workspace-cues.webp)
Cues are named ordered action sequences—not new OBS scenes or copies of any
third-party animation engine. Use **New cue**, enter a name, then add steps:

- **+ Layout:** pick a saved Aftermarket dock layout.
- **+ Hotkey:** pick a registered **native OBS or plugin hotkey** by group
  and readable name. This can include Exeldro Move's per-source start/hold
  actions *when OBS has registered them*.
- **+ Scene / Audio:** choose a main-canvas scene, mute/unmute/toggle a public
  audio input, or run a saved Mixer Group command (mute, unmute, raise/lower
  gain 3 dB). Scene actions select preview in Studio Mode rather than cutting
  program; outside Studio Mode they switch the current program scene.
- **+ Wait:** insert a delay (1–30,000 ms) between actions.
- Move steps **Up**, **Down**, or **Remove** to arrange the sequence.

Cue save errors identify missing or duplicate names, invalid steps, the 48-step limit, the 120-second cumulative wait limit, or persistence failures. The editor remains open after a failed save.

Use **Run cue** to dispatch the sequence; **Stop** cancels pending steps but
does not undo actions already sent to OBS. Running a cue is an explicit
on-air-capable action. A hotkey may start/stop a stream or trigger a scene
transition, depending on its own OBS/plugin behavior. A completed cue means
all supported actions were **dispatched**, *not* that a third-party animation
or scene transition finished.

Cues store stable native layout IDs and OBS hotkey owner identities rather
than mutable names. Missing plugins, removed source hotkeys, deleted layouts,
and ambiguous identities fail preflight before any action executes. If an
action disappears **during** a sequence, dispatch stops at that step; earlier
steps are not rolled back. Cue definitions remain stored so temporarily
unavailable plugins do not erase your work.

Native scene/audio/group steps store the collection filename identity alongside
their UUID or group command ID. A collection rename does not inherently
invalidate the token; a copied collection with a different token does. All
native steps are checked before any action runs, then checked again at their
own dispatch. A missing audio source, deleted scene, stale group membership,
missing group member or out-of-range group gain blocks playback. Changing
collections cancels a running cue. Stop and failure do not roll back earlier
steps. Native action counts describe issued actions, not completed transitions.
Existing version-1 cue files remain readable; older Aftermarket builds do not
understand the new native step types. Scene-item visibility is not part of
this three-step MVP.

To add one-click playback, use **Tools → Aftermarket → Workspace → Action strip → Edit buttons and status readouts… → Add…
→ Cue Deck sequence…**, select the saved cue, and enable the Action Strip if necessary.
Renaming a cue updates its button caption; deleting it disables that button.

Cue definitions are atomically written to
`~/.config/obs-studio/plugin_config/aftermarket/cue-deck.json`.
Up to 32 cues, each up to 48 steps, are supported; total waits per cue are
limited to 120 seconds. Existing scene, filter, and plugin configurations are
never rewritten by creating or editing a cue.

Soma's Assistant can **Save pending steps as Aftermarket cue** or
**Copy selected recipe to Cue Deck**. Each saved cue contains a frozen,
bounded typed action block with exact collection/target identities and
desired values. The preview shows its operations and values; it can be
reordered, removed or combined with layouts, hotkeys and waits in the same
editor. The save opens/selects the existing cue but never executes it.
New direct saves do not create a duplicate Soma workflow. Copies leave
the original recipe intact.

Typed blocks require the compatible Soma plugin, not an active model.
Explicit Run cue or Action Strip playback preflights all steps; Soma
revalidates the block at execution, checks initially satisfied guards and
verifies each native mutation. Missing/stale/unavailable targets, Studio
Mode or unverified readback stop further actions. Earlier steps are not
rolled back. Legacy hotkeys/layouts still report dispatch, not verified
effects. Rhythm-triggered playback refuses cues containing typed blocks.
The new step type requires an updated Aftermarket; do not downgrade cue
libraries containing it.

Cue Deck also uses existing plugin hotkeys for interoperability;
it does not add vendor-specific Exeldro parameter editing, visual animation
previews, completion callbacks, or a general WebSocket macro adapter. Those
need explicit compatibility and runtime testing before being described as
available.

### Embedded Add Source picker

Aftermarket presents OBS 32.2's native Add Source workflow in a compact panel
beside Sources (up to 380 × 400 pixels). **Add new** lists source types as
scrollable, icon-sized rows: click a type once to create it and open its
native Properties editor. **Add existing** has a separate source-type selector
and case-insensitive name filter. Recent sources uses OBS's recent-source
list; select a source type to browse all existing sources of that type.
Existing rows show 64 × 36 previews from OBS’s native thumbnail cache,
with source-type icons when no video preview is available. Monochrome category and fallback glyphs follow row text ink; actual thumbnail images retain their colors. Preview updates
follow OBS’s own thumbnail scheduling; Aftermarket does not render additional
source frames. Select a row, then use the native Add existing action. Both modes share
Make source visible.

The original large thumbnail layout is hidden, not resized into the small
panel. The picker is a frameless modal popup owned by OBS and positioned
inside the main window bounds, rather than an ordinary child widget. This
keeps it above native graphics surfaces; custom transform handles yield
while a modal dialog is active. OBS still owns source identity, creation, selection, add-existing
callbacks, undo and Properties. The panel stays within the main client area;
unknown dialog structures, hidden Sources docks and insufficient initial
space retain OBS's original picker. Use the compact footer **Cancel** button, Escape, or click outside the picker to
dismiss it without creating or adding a source. The tab header stays frameless
and has no close icon; clicks inside its controls
and dropdowns remain active.

The option is **enabled by default** on compatible OBS installations and
can be turned off under **OBS → Settings → Aftermarket → Panels →
Embed Add Source picker in OBS**. It takes effect the next time Add Source
opens; changes in native Settings follow **Apply / OK / Cancel**. Its only
persisted option is sourcePicker/embedded in Aftermarket's
plugin_config/aftermarket/source-picker.ini; it never modifies OBS
source or scene files.

![Compact Add new and Add existing views in real OBS](screenshots/readme/embedded-source-picker.webp)

### OBS-wide MIDI control

On Linux, connect a USB MIDI keyboard, control surface or other ALSA
sequencer source. Open **Tools → Aftermarket → MIDI Control…**, select
its input port, then check **Enable selected controller**. Aftermarket
connects it directly without requiring a separate patchbay. The feature
is initially disabled. The selected client's and port's names are
persisted rather than their transient ALSA numbers; ambiguous identical
name pairs are not automatically connected. Discovery and reconnection
are checked approximately once per second. If the sequencer itself is
unavailable when OBS starts, restart OBS after restoring it.

To map an OBS control:

1. Choose a registered native OBS hotkey, a public audio source's
   **Volume**, or **Mute toggle** from the target list. The selection follows
   that action if the source is renamed.
2. Click **Learn / replace mapping**, then move a CC control or press a
   MIDI note within 15 seconds. The learning message is consumed rather
   than activating the action. A volume mapping requires a CC.
3. Move the learned fader or press/release the learned button again.
   Volume uses OBS's native logarithmic fader curve. Buttons fire on
   note-on edges or CC transitions from below 64 to at least 64.
   A CC must first be seen below 64 before its first rising edge.
4. Select a mapping and click **Remove selected mapping**, then confirm the
   prompt, to remove it. Learning a previously mapped channel/number/type
   explicitly replaces that mapping without a separate confirmation.

The optional **Unmapped MIDI → instrument / pad** selector routes note-on/off,
CC, pitch bend, program changes and pressure messages to an existing
HyperDSP MIDI Instrument / Chip Lab or Sound Pad source via its native MIDI procedure. For Sound Pad, right-click a pad in its control dock and choose Learn MIDI note; the note and channel are saved in that source. Existing Aftermarket mappings take precedence.
The provider determines which messages it supports and whether it can
admit them. Disable the instrument's separate ALSA input if you use
Aftermarket routing, to avoid playing each note twice. Mapped messages
are consumed by Aftermarket instead of also being sent to the instrument.
One controller and one instrument destination are supported in this
first version, with up to 128 mappings per scene collection.

Mappings are persisted atomically in per-collection versioned JSON files
in Aftermarket's own config folder. Invalid/oversized files load disabled.
Native hotkey identity and source UUIDs are resolved again at invocation;
a missing destination is ignored. Collection switching suspends the
previous input before activating the new collection. Controller loss,
changing the route, disabling input and Aftermarket emergency restore
request instrument panic and clear edge state. The recovery action
stops MIDI dispatch, and Resume restores the configured connection.
MIDI processing uses the OBS GUI thread with nonblocking ALSA reads
and a bounded 256-event poll. A batch of exactly 256 events is accepted;
additional queued events or an ALSA overrun drop the batch and request
panic. This is controller routing, not sample-accurate audio scheduling.

Linux builds require ALSA development headers (e.g. libasound2-dev).
Windows/macOS currently show MIDI input unavailable; their native
backends are not implemented. Controller feedback, multiple simultaneous
controllers/instrument destinations, relative encoders, soft takeover,
right-click learning and general filter-property/action mappings remain
follow-up work. Absolute faders currently jump to the received value.
Use explicit mappings for stream or record hotkeys only if intended.

Qualification: `tests/native/run-midi-control.sh` exercises real OBS,
the actual HyperDSP chip instrument, and an ephemeral ALSA sender in
an isolated profile. It covers learn-without-dispatch, volume, mute,
registered hotkeys, persisted mappings, real audio, simulated unplug /
replug, emergency restore/panic and resume. Physical USB controller
behavior and cross-platform operation have not yet been qualified.

### Command Center and Source Inspector

Click the centered **Search or run a command…** field in the OBS menu strip.
The operating-system window titlebar is not replaced. The field uses only
available space between native menus and corner accessories and hides in
narrow windows. **Tools → Aftermarket → Command Center…** remains available
even when the field cannot fit. The native menu bar and Action Strip retain
their own layout and action identities.

When a compatible Pluginarium module is loaded, **Tools → Aftermarket → Plugin Manager…** and the command `/ Open Plugin Manager` open Pluginarium’s existing explorer. The shortcut is hidden when the companion is absent or unavailable. Its native Settings → Plugins page, independent Tools entry, package verification and offline installer remain owned by Pluginarium. Opening the explorer does not authorize installation. The integration was qualified with Pluginarium 0.1.27 on native Linux OBS 32.2; Pluginarium remains an independently distributed alpha, and package verification, dependency review, authorization and offline cleanup remain in that plugin.

The popup opens without enumerating sources or hotkeys. Typing without a prefix searches both the current collection and Aftermarket commands/OBS hotkeys, showing non-selectable **Sources, Scenes & Filters** and **Commands & Hotkeys** section headers when matching results exist. Use the prefixes to narrow:

- `@ camera`: search the current collection with the existing Quick Find
  catalog and ranking, showing only source, scene and filter results.
  Choosing a source pins the inspector without navigating to its scene;
  choosing a scene navigates to it (preview in Studio Mode), and filters
  open their owner's native Filters dialog after validating the filter
  still exists.
- `/ workspace`, `/ source inspector`, `/ recording`: search Aftermarket
  commands and registered OBS hotkeys only. Every hotkey requires an explicit
  confirmation; the bridge resolves its current identity again at
  execution. No shell commands, automatic execution, or new global default
  shortcut.

Use Up/Down, Enter and Escape, or click a result; disabled section headers
are skipped. When an unprefixed search finds matching commands but no
sources, Tab prefixes the query with `/` to narrow it; pressing Enter
activates the selected result directly. An unmatched explicit source or command search displays a non-actionable message. The catalog is populated
once per category per open and is local to the current popup. With a source result
selected, use **View source properties (read-only)** or Shift+Enter for a read-only schema
of the current source, scene or filter. Nested property paths include IDs,
types and scalar boolean/integer/float values. Text, file paths and compound
values are not exposed. The schema is a snapshot, not a live editor; reopen
it for refreshed values. Removed targets and collection changes invalidate
deferred inspection.

Enable **Docks → Source Inspector** to follow the single selected scene item
(in the preview scene in Studio Mode). Pin keeps that target while navigating.
Source search pins the shared source itself, not an arbitrarily chosen scene
item; unpin to follow selection and see item-specific transform values.
When nothing is selected, the inspector explains how to select a source in Sources or search with @ in Command Center. Multiple selection is not silently resolved to one item. Deleted targets and
scene-collection changes clear the pin. Source dimensions, native type,
position, scale, rotation, lock state and filter names/enabled state are
shown; **Find scene usage** displays bounded scene reference paths (not an
exhaustive count). The two native editor buttons retain existing property
and filter presets and OBS's normal dialog behavior. Selection changes
coalesce via native source-list selection signals and frontend events, with
a 750 ms fallback only while the dock is visible. Usage indexing is on demand.

**Inline transform editor:** Click Edit transform on an unlocked top-level scene item. Position, scale, rotation, alignment, bounds and crop are staged in a compact form shared with Unscene. Apply records one native OBS undo action; Discard reloads the live item. Changing selection preserves the draft but prevents applying it to a different item. Returning to the original selection or pinning the original target allows continued editing; external transform changes require discard/reload. Collection changes and deleted targets invalidate drafts. Existing named preset loads remain immediate, and preset controls are disabled while a draft is pending.

**Transform presets:** Select one unlocked top-level scene item (not a
group), type a new name and click the Save icon. Choose a saved name and
click Load to explicitly apply its position, rotation, scale, alignment,
bounds, bounds alignment, crop-to-bounds flag and crop. Presets use the
existing atomic owner-only preset store under the separate `transform:v1`
namespace. Duplicate names are rejected; the trash icon deletes a named
preset only after confirmation. The presets are shared across supported
items and use absolute OBS transform coordinates; source settings, lock,
visibility and identity are unchanged. A pinned shared source without an
item context cannot load a transform. Group children and group transforms
are excluded until their parent-layout side effects are qualified.

### Native filter graph

#### Open the graph

1. Right-click the source in OBS's Sources dock and choose **Filters**.
2. Click the **Graph** icon in the upper-right of the native Filters dialog (hover for its tooltip).
3. Click the **List** icon to return to the original filter lists, preview, property
   editor, preset footer and Restore Defaults. The selected node is
   selected in the native list when returning.

![Native Filters graph with compact controls and contrasting cards](screenshots/2026-12-15/native-graph-minimap.png)

Rounded node surfaces and their title bars follow the active Qt palette;
selection uses an outline, bypass is labeled and its incoming wire is
dashed. Horizontal flow labels native sockets explicitly. Cyan denotes
video, amber denotes audio and purple denotes compatible modulation controls; auxiliary wires use the matching media color with a dashed stroke. The canvas and inline controls adapt to
light and dark themes. [Colorway light-theme example](screenshots/2026-12-03/native-filter-graph-polished-colorway-light.png).

This is a native Qt canvas in the original OBS dialog. It is bound to
the exact source opened by OBS, not the current scene selection. Unknown
native layouts or ambiguous source identity leave the original dialog
untouched. The Graph button is independent of the optional dock.

Same-schema value edits (checkboxes, numeric fields, fixed-choice lists,
single-line and multiline text, colors, file/directory paths and fonts)
update existing graph controls, including modal button previews. Native
undo/redo and external edits use the same value-update path; revision
checks still refuse stale writes. Dialogs reopen with the latest synchronized
value, including the color's alpha channel. A changed property schema
replaces only the affected settings form, retains the node header and
proxy, and reflows the graph geometry. Adding, removing or reordering filters on
the same source also retains unchanged non-auxiliary cards by native filter
UUID; cards whose metadata or automatic expansion policy changes are
recreated. Auxiliary cards are refreshed conservatively when the chain
changes. A changed auxiliary binding, source eligibility, shader or route
updates the affected card from a revision-validated snapshot. The affected
card header and proxy survive; connection rows and changed property forms
are replaced only when their respective data change. Incremental reflow
repositions existing sockets, cables and drag grips by semantic identity,
removing obsolete items. Endpoint and external-source shelf widgets may
still be recreated. An inconsistent snapshot falls back to card
reconstruction; explicit reloads and layout-mode or theme changes can
still rebuild the canvas. Color, file, font and
multiline dialogs retain the settings revision captured when opened.

Alternatively, open **Docks → Source Inspector** and click Graph next to
Search filters. This uses the same canvas and saves positions in the same
local layout store. The dock hides its transform/usage controls during
graph mode; apply or discard a pending transform draft before switching.

#### Navigation and inline editing

| Control | Behavior |
| --- | --- |
| Horizontal flow | In the **View** menu, check or uncheck the current direction. Native Filters starts horizontally; Source Inspector starts vertically. |
| − / +, mouse wheel | Toolbar zoom preserves the viewport center; wheel zoom follows the cursor without changing embedded property values. Text and vector control glyphs redraw at the current scale, up to 200%. |
| Zoom percentage | Shows current magnification. Click to return to 100%. |
| Fit node | **View → Fit node width** fits node width at an editable scale. |
| Fit all | Primary toolbar control. Fit the entire chain. Below half-size zoom, drag the whole node or its sockets; embedded property editors are protected. Double-click a node to focus it. |
| Focus | **View → Focus selected filter** focuses the selected filter. |
| Compact overview | **View → Compact overview** fits the compact signal-flow cards, hiding property forms until an individual node is expanded. Toggle off to return to the previous detail-fold state. |
| Map | **View → Show minimap** toggles the minimap in either graph host; click or drag to navigate without changing processing order. |
| Drag empty canvas / middle-drag | Pan in either direction at any zoom level, including when the entire graph fits. Middle-drag also works over embedded controls. Fit node and Fit all return to the content bounds. |
| Middle-click node header | Fold or expand settings without changing filter order, bypass or typed connections. A middle drag from the header pans instead. |
| Free placement / Tidy / Reset layout | In the **View** menu, position cards (including Input and Output) independently in both axes, repair overlaps, or reset saved positions. Native Filters opens with Free placement enabled; Source Inspector retains its automatic-layout default. |
| Reload settings | **View → Reload settings** refreshes settings and property metadata. |
| Add filter… / Remove selected filter… | Primary **Add** button in native Filters searches compatible filter names/IDs and press Enter to add; **View → Remove selected filter…** confirms undoable removal. |
| Right-click empty canvas | Add a filter node, fit the graph, toggle the minimap, or tidy when Free is active. |
| Right-click node title | Focus, open native properties, choose/reset node accent color, or confirm removal. |
| Drag node title or grip | Reorder in automatic layout, move visually in Free mode. Below 50% zoom, the entire node body is a drag handle. Endpoints move only in Free mode; their positions persist per source and orientation, and moving them never changes the native filter order. |
| Plugin action buttons | Invoke the plugin's declared native action, after checking the current filter, property visibility, enabled state and settings revision. URL buttons remain in the native editor. |
| Native Filters… | Return to List and open the selected node's complete native editor. |
| Output → Preview | Toggle a small live monitor of the selected source after its complete native filter chain. Also available from the canvas context menu. |


**Tabbed Properties / Filters** is an opt-in setting in Settings →
Aftermarket → Panels. It adds Properties and Filters tabs to the native
source editors. Selecting the other tab closes the current native dialog
and opens the corresponding editor for the same source at the same
window position, rather than embedding two independent live property
transactions inside a new window. OBS's normal Save / Discard / Cancel
behavior is retained. A different source's already-open editor is not
closed automatically. The Filters tab includes the existing List/Graph
switch. The setting is off by default, is persisted as `unifiedSourceEditor` in
`rules.json`, and is supported for ordinary inputs and scenes. Switching
tabs can reset session-local graph presentation state.

Cards use contrasting theme-derived body surfaces, stronger outlines,
and more saturated media or custom-color headers with accent strips.
Bypassed cards remain dimmed at 72% opacity, while ports remain visible.

The primary graph controls occupy one horizontal row of equal-width/height
circular buttons (normally 30 logical pixels, scaling up with the application font), plus a labeled **View** menu button for secondary commands. Icons occupy about three quarters of the button diameter. A subtle vertical divider separates the zoom cluster from the fit and view controls. Hover for each primary action's name; the View menu lists its items with text labels and checkmarks. Native OBS assets are
used wherever appropriate; graph-specific icons use the theme's actual
button-label ink. The zoom percentage remains a clickable number. In
narrow windows the primary toolbar scrolls horizontally instead of compressing
or wrapping its controls. In native Filters the List/Graph switch stays in
the panel header; in Source Inspector it remains reachable with the graph controls.

On very narrow graph hosts, where the regular card would need to shrink
noticeably to fit, cards switch to a compact width and reflow property rows
(for example stacking a slider caption above its track and numeric field).
The cards return to the regular width when space is available; no controls
are removed.


Native plugin actions are not ordinary value edits: their callbacks can
perform plugin-defined work, and OBS's callback return value requests a
property refresh rather than confirming action success. The graph does
not promise Undo for these actions. Embedded buttons keep native focus
and click behavior; below 50% zoom, zoom in to operate them safely.

The Output monitor is enabled by default in the native Filters window.
Graph mode temporarily moves the existing List-mode OBS preview
display into the Output node, retaining OBS's native renderer and frame
cadence. Switching to List or disabling the monitor restores its original
parent, layout and constraints. No separate capture or readback runs in
this host, and the monitor is not suspended simply because OBS is live.
It follows the graph zoom and position, and hides if its native surface
would be clipped, too small, or covered by the minimap. Preview display
is suspended during canvas panning, node/wire dragging and zooming; it
resumes after 180 ms of quiet time when visible. This does not pause
the underlying source or broadcast. The toggle is session-local.

Source Inspector has no native List-mode preview to borrow. Its optional
monitor retains the separate bounded capture of already-showing video,
up to four frames per second within 256 × 144 pixels, preserving aspect
ratio. That capture pauses while outputs are active and skips hidden,
offscreen monitors and the same navigation gestures and quiet period; it
never activates a source. Both hosts show the selected source after its filters, not OBS Program.


Overview is a presentation-only mode in both graph hosts. Its per-node
expansion state is independent of normal detail mode and resets when the
source or mode changes. The enabled switches, processing order, typed
sockets and external connection rows remain available; right-click a
collapsed title to open the full native editor. As with Fit all, double-click
a node to focus it if the overview is below the editable zoom threshold.
Each node subtitle identifies its position in the native chain (for example
`Node 2 of 5`). Collapsed and overview cards also show a compact one-line
summary of up to three readable scalar setting values, elided to the card
width with the complete text in its tooltip; expanded cards show their
controls instead.

The minimap is optional, includes a zoom readout and outlines the current
viewport, and hides in narrow canvases. It draws node geometry rather
than OBS video frames. Both graph hosts expose the map through their
canvas context menu. The toggle is local to the open graph view.

![Minimap and purple custom node accent in the actual OBS Filters dialog](screenshots/2026-12-03/native-filter-graph-minimap-accent.png)

Choose **Node color…** on a node title to tint its header, or **Reset node
color** to restore the theme-derived default. Colors use the local
graph layout store, by source/filter UUID, independent of orientation.
The typed audio/video socket colors and native filter settings remain
unchanged. Free mode and Reset placement do not reset node accents.

The canvas displays source input, filter instances and output in native
processing order. Audio and video still execute in their respective OBS
callbacks. Switching sources returns the viewport to the start.

Nodes expose current visible boolean, integer, floating-point, simple
text, fixed-choice, color/alpha, file/directory paths, fonts and multiline
text settings, including supported nested groups. Numeric and text
changes commit on editing completion; checkbox and list changes commit
directly. Metadata controls ranges, steps, disabled choices and visibility.
Nodes initially show up to twelve controls; Show all expands up to 128.
Expanded forms larger than twelve controls stay bounded in a scrollable
settings area instead of stretching the card; scroll it with its scrollbar
or the mouse wheel while pointing at the form (the wheel scrolls the form
rather than zooming the graph there). More compact rows stack when the
scrollbar reduces the available width. No properties are removed.
Long chains initially collapse nodes; click the chevron to expand.

Multiline text opens a native Qt plain-text editor with accept/cancel.
Path pickers respect declared path modes and filters; font selection
writes OBS's face/style/size/flags object. Passwords, deferred updates,
URL action buttons, editable lists and other unsupported widgets remain in
the native List editor. Visible supported default-type plugin action buttons
invoke the native callback, not an undoable value edit. Value changes use guarded native undo rather than
writing through a separate settings store.

Property rows use a compact label/control layout when the full label and
editor fit. Native sliders can share a row with their caption and precise
numeric input; the slider track retains at least 80 logical pixels and
the numeric field retains its required size. Long captions or wide numeric
ranges fall back to stacked rows. Groups retain their headings, and file,
font and multiline editors keep a full-width button. No properties are
removed to make the cards smaller.

Select a node and use its checkbox for the actual filter enabled state.
Bypassed nodes fade to 72% opacity, including their settings and drag grip.
They remain editable, selectable and connectable; re-enabling restores full
opacity. Changes from the native OBS editor are reflected in the graph.
In automatic layout, drag the node title or small grip to an insertion position; the
highlighted line previews the drop. In Free mode, the title or grip moves the card
without changing processing order. The graph supports native category-safe
reorder, not arbitrary independent execution.

#### Native and auxiliary connections

Ports are generated from the live source and filter audio/video flags.
Audio-only and video-only filters have one matching input/output pair;
combined filters have separate audio and video pairs. Wires show the native
order within each media lane, skipping filters that do not process that
lane. Hover a socket for its media type. During a drag, compatible targets
are highlighted and incompatible targets are dimmed; direction, media type,
existing adjacency, self-connections and native category boundaries are
checked before accepting a connection. Connecting a dual-media filter still
moves the whole native filter, not just one lane. Plugin-specific auxiliary inputs are separate from native chain ports.
HyperShaderFX filters expose the live texture channels declared by the
loaded shader, even when node settings are collapsed. A shelf of eligible
external video sources appears beside the graph. Drag a source output to
a texture input (or reverse the gesture) to select the existing native
source binding by UUID and switch that input to OBS Source mode. The
dashed wire represents the external capture, not a native filter reorder.
Use × on a bound texture row to disconnect it. Existing image, spectrum
and noise modes remain available through filter settings.

For this adapter, only already-showing, enabled, unfiltered known leaf
video providers (color, image, media and supported capture source types)
are eligible, and the filtered source itself is excluded. Candidate lists
come from HyperShaderFX's native source picker, bounded to 64 sources;
settings and candidate eligibility are revalidated at drop time. Hidden,
removed, filtered, scene/group and arbitrary plugin sources are not
activated or rewired. Existing unsupported bindings are left intact and
shown as unavailable to this adapter. Shader switches and source changes
refresh the ports.

**HyperDSP sidechains:** Dynamics, Color, Time, Space, Spectral and
Formant expose an auxiliary audio-peak socket for each existing modulation
route whose Source is set to Sidechain audio peak. The label names its
destination parameter. Wire an eligible external audio input to that
socket to set the native source UUID, preserving the route's destination,
amount and detector settings. Disconnect clears only the audio source;
it does not disable or delete the route. The source picker supplies the
candidates; the receiving source, filtered sources, disabled sources
and non-input providers are excluded from new connections. Audio and
video auxiliary sockets are not interchangeable. HyperDSP owns the
passive audio tap and its mute/stale-packet behavior. Existing unsupported
bindings are preserved.

**HyperDSP Effect Builder graphs:** existing source-11 modulation routes
in a schema-1 HyperDSP Graph also expose audio-peak sockets, labeled by
their destination macro. Wiring replaces only that route's channel UUID
through HyperDSP's own validated apply procedure. The accepted graph must
match the editable definition; a rejected draft or pending crossfade
blocks the edit. Graph routes require a nonempty channel: the × action
therefore removes the route (its tooltip identifies this), rather than
clearing the channel. Native undo restores the exact prior graph using
the same validated procedure and refuses a changed graph or filter
chain. Other graph settings and macro values are not overwritten. Graph
reconfiguration is structural; HyperDSP's existing crossfade and latency
rules apply. Create new routes in the Effect Builder; Aftermarket does
not invent macro destinations or silently create routes.

**HyperDSP → Framerot control:** Set HyperDSP Transient to multiband
on an external audio input. On the video source, select Framerot
Instrument and enable Packet editing. Its graph exposes a purple
Transient → Spectral low/mid/high input. Drag from the matching external
control card to this input. The cable configures Framerot's native source
and attached-filter UUID binding, not the OBS processing chain. Use
Framerot's native Audio modulation depth to set the strength (0–200%);
each signed contour modulates its corresponding spectral control, with
manual values retained and effective values clamped. The × action clears
only the source/filter binding; undo restores it. Eligible producers are
enabled multiband HyperDSP Transient filters on enabled external audio
inputs, up to the graph's existing 64-candidate limit. New UUID-aware
Framerot builds are required; older versions do not expose this socket.
Renaming a producer retains its identity; disabled, removed or stale
providers fall back to manual values. This is one provider-owned
three-band route, not arbitrary per-parameter modulation.

This does not support arbitrary intermediate textures, scene branching,
Sight outputs or Timeline control ports yet.
Drag an output port to an input port (or the reverse gesture) to place the
output's filter immediately before the input's filter. The source output
moves the connected filter to the start; the terminal output node's input
moves the connected filter to the end. The curve preview highlights a valid
insertion; same-direction ports, self-connections, existing adjacency and
category-crossing drops do not change the chain. Native undo covers each
successful connection. Escape cancels either gesture; changing source or
hiding the canvas also cancels it. The color swatch opens a native Qt picker, including
alpha only for properties that support it; cancel makes no edit.
Settings edits record undo/redo with exact pre/post user-settings snapshots and
refuse stale edits/history rather than overwriting external changes.
List restores the original editor in either host. Native chain ports edit
OBS processing order; auxiliary ports bind existing owning-plugin inputs.
Neither creates arbitrary parallel processing or intermediate textures.

**Free layout:** Native Filters opens in Free mode. In Source Inspector,
enable **View → Free placement** to position filter nodes independently
of processing order. Drag the title or grip in either axis, including
above or left of the original chain;
the outline previews the destination and the existing wires are redrawn
on release. Drops that would overlap another card or endpoint are refused;
this does not automatically rearrange existing positions after a property
expansion or native reorder. Use **View → Separate overlapping nodes**
(Tidy) in Free mode to resolve such overlaps:
it prioritizes saved positions, then automatic nodes in native order, moving
intersecting cards perpendicular to the flow. It saves the repaired layout
without changing filter settings or processing order. Port wiring still reorders the native chain. Input and
Output are movable in Free mode and participate in Tidy and Reset. They
return to automatic anchors when Free is off. Positions are saved atomically
in the owner-only local `plugin_config/aftermarket/filter-graph-layouts.json`
configuration, shared by both graph hosts and scoped to the source UUID
and horizontal/vertical direction, not in filter settings or scene data.
Toggle Free off to view the automatic chain without discarding positions;
turn it back on to restore them. Reset layout clears saved positions for
the current source and direction without changing filter order. New nodes
start in their automatic slots; use Tidy or manual adjustment if they overlap. Free mode must be enabled to view saved positions.

**Inline filters:** Search names, check/uncheck the enabled state, or select
a filter and use the arrow buttons to move it within its native filter
category. Existing filter objects remain attached during toggles and reorder.
The plus button opens a compatible registered filter-type picker and
creates a uniquely named filter using its defaults. The trash button
confirms removal of the selected filter from the shared source. Add and
remove use native OBS serialized source data for history, retaining the
UUID, settings, enabled state and original chain position on restoration.
Restoration recreates the removed filter; transient runtime state is not
preserved. Nonduplicable, unavailable or oversized (over 1 MiB serialized)
filters are excluded from undoable removal; use the native Filters dialog
for these and for full property editing.

**Undo/redo:** A changed transform preset load, filter toggle, reorder, addition or removal
creates one nonrepeatable entry in OBS's Edit menu history. Replay resolves
the original source UUID and scene/item or filter identity, checks the
collection and expected current transform/chain state (including the serialized filter when removing it), and refuses stale
or incompatible targets. Undo and Redo report the latest replay outcome
in the matching Source Inspector or native Filters graph feedback, the
existing OBS status bar (when present), and a warning in the OBS log on
failure. Reasons distinguish changed settings, changed chain/bypass,
missing targets, changed collections and unavailable restore/provider
conditions. OBS may advance its history even when replay is skipped;
a failed restore/provider operation is not a guarantee of zero mutation.
Out-of-band edits are not silently overwritten. There is no automatic
retry or second undo stack. The native history is not a persistent
preset library.

The graph uses a shared row for short labels and controls when they fit,
retaining full-width stacked labels for wider controls and longer captions.
Checkbox labels remain inline. Native integer and float slider metadata
produces a horizontal slider with an exact numeric field beside it, using
the declared bounds and step. Mouse-drag preview updates the displayed
number; release commits one revision-checked native edit with undo.
Keyboard slider adjustments commit directly; extremely large slider step
counts fall back to the numeric editor. It uses Aftermarket's property
metadata adapter and native Qt controls; it does not embed a copied OBS
private property editor.
Unsupported properties use the original OBS dialog. Property search,
Sight map/control sockets and Timeline control ports remain follow-on
work. Aftermarket is GPL-3.0-or-later. Emergency restore removes custom UI,
including the alternate graph panel, without undoing completed edits.
Native graph emergency recovery and simultaneous layout edits in multiple
windows still need dedicated runtime qualification.

#### Graph verification

The interaction pass adds native title-drag/undo, canvas context menu,
filtered node search and Enter-to-add checks. The native GUI runner
snapshots itself and its probe before execution and uses a disposable
profile; its probe refuses a non-isolated profile.

The visual refresh passed 21/21 native-window checks in default dark and Colorway Neumorphic Rosé Pine Dawn, including palette changes, rendered header/body surfaces and selection/bypass state. The staged build passed 82/82 existing graph checks, 12/12 texture and 10/10 standalone sidechain checks, and 55/55 CTests. The earlier native-window checkpoint `ec6b4d5` passed 15/15 native window
interaction checks, 81/81 existing graph checks, 41/41 native preset
checks and 55/55 CTests on Linux OBS 32.2.0. The earlier graph adapters
passed 12/12 texture, 10/10 standalone sidechain and 11/11 Builder checks.
Actual shader pixels and DSP output were measured; the Builder disconnect
and undo restore its graph definition through the owning plugin.
One early switch crash was diagnosed and corrected. A separate staged
libobs worker crash before the switch remained unexplained; the staged
retry passed. Windows/macOS native interaction, current live-session
acceptance, dedicated remove-dialog and recovery checks are outstanding.
See [CI and package verification](ci.md#native-filter-graph-qualification--2026-12-03)
and the development history for scope.

### Contextual notes

Use the existing command center to search for a scene, source or filter
with `@`, then right-click the result to open its private note editor.
Quick Find provides **Add note…** or **Edit note…** in its result context
menu. In the Source Inspector, right-click the source heading, scene-item
transform description or a filter row to attach a note to that specific
object. A circled information glyph appears only on objects with notes.
Hover to read the note as a native tooltip, or click the glyph to edit.
The filter checkbox and plugin icon remain independent of the note glyph.

Save explicitly; Cancel leaves the previous note unchanged. Clear the
text and save to delete the note. Notes are plain text (up to 4096 characters);
HTML characters remain literal. The normal tooltip theme and maximum-width
preference apply. Scene/source/filter note text participates in Quick Find
and @ search; item notes are visible in their scene-item inspector context.
Right-click a native Scenes or Sources row and choose **Add note…** or
**Edit note…**. The same note appears as a small theme-aware circled glyph
beside the source visibility/lock controls or at the trailing edge of a
scene list row. Hover to read, click to edit; objects without notes have
no extra glyph. A source row attaches to the shared source, not a specific
placement (use the inspector for placement notes). Scene grid mode,
actively edited scene rows, and scene rows without sufficient spare width
retain their native appearance; the context-menu note action is still
available. Native filter dialogs are unchanged. Notes on filters remain
accessible in the inspector and search.

| Source marker | Scene marker |
| --- | --- |
| ![Native source note glyph](screenshots/readme/source-notes.png) | ![Native scene note glyph](screenshots/readme/scene-notes.png) |

![Native hover note tooltip](screenshots/readme/note-tooltip.png)

Notes are stored locally in Aftermarket's `context-notes.json` using stable
OBS UUIDs, with the parent UUID for filters and owner scene UUID plus scene-item
ID for item notes. One note per attachment. The file is separate from scene
collection export and workspace checkpoints, is not encrypted, and is never sent to a broadcast output. Back it up separately.
Shared source notes are distinct from notes on individual placements. Renames
do not change identity. Deleting an OBS object does not automatically delete
its stored note; only currently discoverable objects appear in search.
Explicit saves validate the target, compare the previously loaded text and
use an atomic owner-only file update. Invalid or conflicting data is not
silently overwritten. No new polling or rendering thread is used.

### Quick Find: jump to sources and filters without another dock

Open **Tools → Aftermarket → Find Sources…** to search the current OBS scene
collection in a compact, temporary palette. The search matches **source,
scene, and filter names**, OBS source types, and common source file paths or
URLs. Results include named canvases, friendly source types, distinct placement and root-scene counts, and complete usage paths in the tooltip and Used in menu. Scope, source type, and canvas selectors filter the popup; only types present in the current scope are offered. The No scene placements scope is a conservative candidate list, not proof that a source is safe to delete. Filtering is local to
OBS; it doesn't send content elsewhere. Click outside the palette or press
Escape to dismiss it; opening its result context menu does not dismiss
the palette.

- **Enter** opens the selected result: a main-canvas scene or a source with one main-canvas placement navigates to that scene. Shared sources open Properties instead of arbitrarily choosing an occurrence. A filter or secondary-canvas scene opens native Filters. When Studio Mode is on, scene navigation targets
  the **preview**, not the on-air program.
- **Properties**, **Filters**, and **Go to scene** are independent actions.
  Typing in the search box does not change the live scene or source settings.
  Changes to sources, filters, canvases and scene items trigger coalesced refresh while Quick Find is visible. Refresh also rebuilds manually; opening the popup always gets a fresh catalog. Repeated queries reuse prepared case-folded catalog fields, and bounded ranked results retain stable entry identities rather than rescanning each entry for every display row. No refresh timer or scene subscriptions run while Quick Find is closed.
- **Used in…** lists individual placement paths. Select a main-canvas occurrence to Go to scene, or Reveal in Unscene without changing the program/preview when a compatible Unscene is installed and the path is supported. Copy placement path is available for every listed occurrence. Secondary-canvas navigation is not implemented through the main frontend; properties/filters and paths are still available. Traversal and displayed usage are bounded; nested-scene routes can be reached through their separately indexed owning main scene but Unscene currently expands groups rather than embedded scenes. Command Center shares the upgraded catalog and ranking when opened; its separate popup does not have the Quick Find facets or live-refresh timer.
- When Source Dock is loaded, **Pin to workspace** creates a native source or scene dock without switching scenes. Right-click eligible asynchronous video results for **Off-air frame limit…** if Frame Interleave Filter is loaded. See the optional integration sections above.
- For one-click entry, add **Find sources** in the existing
  **Aftermarket → Workspace → Action strip → Edit buttons and status readouts… → Add… → Find Sources button** editor.
- For keyboard entry, assign a shortcut to
  **Aftermarket: Quick Find sources and filters** under
  **OBS Settings → Hotkeys**. No conflicting shortcut is assigned by default.
  OBS saves the custom binding in its scene collection.

The palette stores source identities by UUID and resolves them again before
opening an OBS dialog or changing scenes. Deleted sources and stale filters
are rejected instead of being redirected to another source. It is not a
replacement for Quick Access Utility's manual/dynamic docks, and it doesn't
modify OBS's docking layout.

![Search results include both an OBS source and its filter](screenshots/readme/quick-find.webp)

### Alternating Scenes and Sources backgrounds

In **OBS Settings → Aftermarket → Appearance**, turn on **Scenes** and/or
**Sources** alternate rows independently. The Workspace's detailed
**Panels → Alternating list backgrounds** editor remains available for
choosing custom row colors. By default both are off.
**Normal rows** and **Alternating rows** can each use a chosen solid color
or **Use theme** to return to native Colorway/OBS styling. **Strength** controls
the alternating-row contrast for Scenes and Sources together: **0%** removes
the difference between normal and alternating backgrounds, **100%** uses the
original theme/chosen colors (the unchanged default for existing settings),
and **200%** doubles the color difference with RGB values clamped safely.
It uses the existing theme's colors unless you explicitly choose custom
ones; selection, hover and source-specific coloring remain native.

The Strength slider is available in **OBS Settings → Aftermarket → Appearance**
and **Tools → Aftermarket → Workspace → Panels → Alternating list backgrounds**.
The Workspace previews changes while you drag and saves on release. Native
OBS Settings stages the value until you choose Apply or OK; Cancel discards
unapplied edits. The settings are stored atomically as listRows.strength in
rules.json, and turning stripes off restores the original palette and
stylesheets.

![Native Aftermarket Appearance settings with alternating row Strength slider](screenshots/readme/alternating-row-strength.webp)

This augments the **existing OBS widgets**. The built-in scene selection and
hover colors remain native; source-specific row colors assigned through OBS
are preserved. Scene *grid mode* stays untouched. Other OBS/third-party lists
are deliberately excluded until their native behavior can be checked.

![Alternating row colors on native Scenes and Sources lists](screenshots/readme/alternating-scenes-sources.webp)

## Mixer and AudioBus

Enable **AudioBus routing view (Audio Mixer)** in **OBS Settings → Aftermarket → Mixer**. The native Audio Mixer and AudioBus remain **two alternate views inside the same dock**, not two vertically stacked panels. The **interactive AudioBus switch** shares a compact bottom edge with output loudness indicators: click **AudioBus** to open the routing view, then **Audio Mixer** to return. The original OBS audio controls are preserved, and emergency recovery **Ctrl+Alt+Shift+F12** restores the native mixer without changing scene or audio routing.

**Audio channel sizing:** OBS audio channels size from their controls and available layout space, **not from the length of their names**. Vertical channels use OBS's own width allowance (up to its native 110-pixel limit), rather than artificially restricting every label to 68 pixels. Names such as Live Latent: TTS stay fully visible when they fit; genuinely long names truncate only at the actual channel boundary. Horizontal mixer rows also retain their available label space. The complete OBS source name and native mixer controls are unchanged, and the original label sizing policies and minimum widths are restored on detach/emergency recovery.

![Native Audio Mixer: Live Latent TTS shown in full, very long name truncated, both channels equally wide](screenshots/readme/mixer-name-independent-width.webp)

**Compact rotary channels:** In the horizontal mixer with gain knobs and **Pan and sync as knobs** enabled, the native dB label moves beneath the main gain knob. Pan and sync knobs sit opposite the original mute and monitor controls. Right-click the sync knob to enter an exact millisecond value, or drag up/right or down/left or scroll to adjust the endless encoder by 10 ms per combined drag pixel or wheel detent (Shift: 1 ms). The indicator wraps; the actual offset saturates at the existing ±999999 ms range rather than wrapping. Hover shows current pan or sync. The offset label reads **Sync**, and the 32px pan and sync knobs carry **PAN** and **ms** micro-labels so both remain identifiable when the inline labels are hidden in compact or narrow layouts. The 32px pan and sync knobs share the main gain knob’s face and theme-derived gradient colors, but use only one value scale. Pan retains its pointer; sync uses its rotating accent segment without a center pointer. Both use relative, no-jump drag in the gain knob’s direction: up/right increases, down/left decreases. Shift slows drag to one tenth speed. Pan retains its bounded balance and native wheel/keyboard behavior. Pan indicates deviation from center; the sync accent segment rotates with the relative encoder. Neither small knob samples audio or runs an animation clock; animated custom gradient fills and peak rings remain on the gain controls. Recognized native Pinned, Active and Inactive states are represented through the source title styling (accent and bold, normal, and muted respectively), without a separate status badge. The native label is retained and unknown status text falls back to native display. The source name and its menu indicator use the reclaimed full header width. Side-by-side channels reserve two title lines, with the last line elided when necessary. Switching off rotary presentation restores the native header and adjustment row. Recognized side-by-side channels keep their compact arrangement even when OBS initially allocates a narrow width; integrated rotary strips request the minimum width needed for their controls, subject to the native maximum. The stacked mixer retains its separate narrow-width fallback. These changes retain the original fader, meter and source settings.

![Compact rotary mixer channels in an isolated OBS test profile](screenshots/readme/mixer-rotary-current.png)

In the side-by-side (vertical-fader) orientation, **Pan and sync as knobs** with integrated rotary peak meters places mute and monitor in a horizontal pair above the gain knob, with the native dB readout and pan/sync pair below it. The channel keeps its native 110px width. Both pairs span the gain face rather than clustering around the center. In stacked (horizontal-fader) channels, the original left/right arrangement remains: mute and monitor at left, gain in the middle, and pan and sync at right. The gain and both side pairs share one layout row; the dB readout occupies its own row beneath the gain so it does not skew alignment. Mute and monitoring buttons use square theme-derived bounds to avoid squashing their circular indicators, with their native icons and actions retained. Gain and integrated peak rings retain their minimum footprint after native theme/layout changes; pan and sync use centered square paint geometry. Detaching restores native sizing bounds. Existing knob sizes, theme colors, gestures, and native source settings are retained. Source-name buttons in supported OBS VolumeName rows paint a palette-aware vertical ellipsis in their existing indicator bounds; the native menu and drag-to-reorder behavior are unchanged. Turning off adjustment knobs restores the original native layouts.

![Side-by-side compact rotary strips wrapped in the native OBS mixer](screenshots/readme/mixer-rotary-columns.png)

**Output loudness dots:** With AudioBus routing enabled, five compact indicators share its footer on both mixer faces. Hover for exact momentary (400 ms), short-term (3 s), integrated (since reset), loudness range (LU), and maximum true peak (dBTP). Select OBS track 1–6, choose a -23, -16, or -14 LUFS reference, reset history, or hide the dots in **Output loudness** in the mixer title menu (also available by right-clicking the dots). Default track 1 / -14 LUFS is a selectable reference, not a required broadcast standard. Green indicates near target or peak below -1 dBTP; amber warns of louder-than-target or near-full-scale peak, red warns of >4 LU above target or peak at/above full scale; LRA is informational. Below-target loudness is neutral, and missing/silent readings are unavailable. The track is explicitly selected, not automatically inferred from stream encoder settings. Settings persist in `mixer-loudness.ini`; measurement history restarts on track change, reset, disabling, or audio discontinuity. Disabling the dots also stops the periodic display refresh; enabling them starts it again. The tap is read-only, consumes the native output mix on a bounded worker queue, and does not alter gain, routing or monitoring. A worker startup failure leaves measurement unavailable and logs an OBS warning identifying the output track and failure reason; it does not register the audio callback. Bundled MIT libebur128 v1.2.6 implements EBU R128; no separate Loudness Dock installation required. Linux stereo verified; other speaker layouts and platforms not runtime-tested.

**Responsive mixer grid:** With AudioBus routing enabled, the horizontal native mixer automatically wraps channels into up to four columns when the available scroll viewport can accommodate them. Integrated rotary rows can wrap from 156 logical pixels per cell, subject to the actual native minimum width. Ordinary fader rows retain their 240 logical pixel floor. Resize back to a narrow dock and the original single-column list returns. The side-by-side orientation also wraps compact integrated rotary strips into rows when every row fits within the viewport, otherwise keeping the native horizontal scrolling row. Full-height faders are never wrapped or compressed. Toggle **Auto mixer grid** in the mixer title's three-dot menu to disable or re-enable wrapping; the choice persists in `front-audio-controls.json`. Grid cells are the actual native widgets, not copied controls. Their order follows the same saved source UUID sequence, and resize changes are debounced. Unrecognized or mixed widget layouts are left alone.

![The same five native mixer channels wrapped into four columns](screenshots/readme/mixer-rotary-grid.png)

**Manual channel order:** Open the mixer title's three-dot menu and enable **Unlock channel ordering**. Drag a source name onto another channel to move the complete native channel, in either mixer orientation. Disable the same option to lock the saved positions. Order is saved by OBS source UUID (not display name), retained across temporarily hidden channels and reapplied when native channel widgets are rebuilt. New channels follow the saved channels; **Reset channel order** clears the saved order and restores the original native layout. Ordering starts locked on restart. This changes presentation only, never gain, routing, or the OBS Sources list. AudioBus follows the same saved order as soon as its face opens, with additional routes appended in their normal order. Reset returns AudioBus to its default source ordering. Unsupported native layouts are left untouched.

**Remember channel order per scene:** Enable this optional setting in the same mixer menu. Dragging unlocked channels now saves an arrangement for the current Program scene's UUID. Scenes without a saved arrangement inherit the global order. Switching scenes restores their respective order, including in AudioBus through its existing order provider. **Reset channel order** removes the current scene's override and returns to the global order; turning scene ordering off restores global mode without discarding saved scene arrangements. Scene ordering remains locked on restart, and order edits are unavailable while no Program scene is resolved. This changes presentation only; shared audio inputs, gain, monitoring and routes remain native OBS state. In Studio Mode the ordering follows Program, not Preview.

**AudioBus (alternate routing view)** is a compact source-to-output patchbay. Numbered outputs and the monitor destination use true 28px circles with matching hit geometry; short docks scroll rather than flatten the nodes:

- **Click a source node to select it**, then click a numbered destination to toggle its route or drag the source to connect. Clicking an already-connected track toggles it off; repeating a drag never disconnects it. **Show all wires is enabled by default**, showing every source connection immediately. You can turn it off in the dock menu for a selected-only view. Hovering a source or output highlights related paths without modifying routing or hiding unrelated wires while the all-wires view is enabled.
- **Keyboard:** Tab into the routing canvas to show its focus ring. Up/Down select the previous/next source; keys 1–6 toggle tracks 1–6 on the selected source; M toggles the selected source between Off and Monitor and Output; Shift+F10 or the Menu key opens the native monitoring menu. These keys are consumed only while the canvas has focus.
- **Routing display controls are in the Audio Mixer dock’s three-dot title menu, only while AudioBus is open:** **Show all wires** is a native checkable menu action that opens **checked by default**, and **Refresh audio routes** re-queries OBS immediately. Their separate checkbox and refresh button have been removed from the routing header. Reopening the menu preserves the wire toggle state, while normal automatic route/signal refresh continues. The menu, checked state, hover/focus presentation, fonts and refresh glyph honor OBS’s current Qt theme: the refresh shape comes from QStyle, tinted with the menu’s actual text palette rather than the desktop icon theme. Switching back to the original Audio Mixer hides the routing-only menu entries.
- The six **circular output nodes** represent OBS's actual tracks 1–6. The separate circular **headphones node** represents OBS monitoring, not Track 7. **Left-click** the headphones to toggle Off / Monitor and Output for the selected source; **right-click** it for the native monitoring menu. OBS32 and earlier expose **Off / Monitor Only / Monitor and Output**; OBS33 and newer expose **Off / Monitor On**. Aftermarket does not emulate the removed Monitor Only state by changing track assignments. There is no bottom monitoring dropdown. Dragging to headphones preserves an existing Monitor Only connection and never rewrites track assignments. The selected source is identified by OBS UUID, not its potentially duplicated or renamed display name.
- **One outline per node, two distinct colors:** selection is blue (the theme's Link role), and **measured active audio is green** when the theme's Highlight and Link colors would otherwise both be blue. Colors remain palette-derived, adapting to OBS themes. A selected source retains its blue outline whether silent or active; an **unselected active** source and active output circles use green. Selection takes precedence, without a second ring or activity dot. Inactive unselected nodes stay subdued. Output activity aggregates the eligible routed sources and respects Monitor Only. Tooltips retain the distinction between silence, muted, and unknown states. The source-type icons remain on the left, and removing the dots makes extra room for longer source names. All highlights use the active OBS theme palette. A highlighted output **does not prove a physical playback device is audible**.
- The graph owns source selection and routing, so the **Outputs** heading, duplicate source selector, lower output-button row, bottom Monitor dropdown, and verbose stats are gone. Clicking or dragging to the circles keeps native OBS routing behavior; clicks on transparent square corners do not toggle a circle. In narrow docks the headphones stay pinned at the top. Hover previews and **Show all wires** continue working.

![AudioBus routing with active source cards and outputs highlighted by their outlines, without status dots](screenshots/readme/audiohub-activity-outlines.webp)

![AudioBus Show all wires and Refresh actions in the existing dock three-dot menu, with a theme-colored refresh icon](screenshots/readme/audiobus-title-routing-options.webp)

![Right-click the headphones for the native OBS monitoring modes](screenshots/readme/audiohub-monitor-menu.webp)

**Automatic refresh:** AudioBus coalesces OBS source and filter changes into
a lightweight 200 ms generation check; unchanged routing data is rescanned
at most about every five seconds as a fallback. Meter activity remains
independent. Hidden views stop their timers, and showing the view or using
Refresh audio routes performs an immediate scan. Playback-device discovery
still occurs on show or explicit refresh.

The native mixer front uses the same generation signal for external pan and
sync changes, with native widget topology and scene/transition events also
invalidating reconciliation. A lightweight saved-order check detects OBS
reordering existing rows, without enumerating native sources while idle.
The visible mixer checks for changes every 200 ms with a five-second
fallback; hidden pages suspend polling and reconcile on reopening.
Existing explicit edits and channel-settings menus still query native state.

**Native routing history:** Track connections and monitoring-mode changes made
through AudioBus are recorded in OBS's own Edit → Undo/Redo history. Repeated
connections or unchanged modes do not create history entries. Replay resolves
the original source UUID and collection filename token, and refuses to overwrite
a routing mask or monitoring mode that differs from its expected value. A
skipped replay logs a warning; prior unrelated edits are not rolled back.
Managed independent device-send gain, pan, delay and mute/unmute edits
also use OBS history. Full user-setting snapshots retain saved gain while
muted. Replay requires the original collection, source, unique owned filter,
enabled state and expected settings; linked or duplicate sends and externally
changed settings are refused. Creating and removing managed independent
sends also records native history, including the complete filter snapshot,
UUID, enabled state and position. Replay refuses changed filter chains,
settings, external/duplicate/linked sends and identity collisions. Restoring
a send requires an available destination and passes the original direct
desktop-capture feedback guard. A missing destination is never replaced
with the default playback device.

### Independent device sends (optional Audio Monitor integration)

Install [Exeldro's Audio Monitor](https://obsproject.com/forum/resources/audio-monitor.1186/) and restart OBS. When its real `audio_monitor` filter type is registered, AudioBus discovers playback devices through OBS. They appear as named destinations below the six track circles; the native headphones destination remains separate. Refresh audio routes or reopen AudioBus to discover device changes. Without the optional plugin, no device nodes or substitute playback engine appear. In the routing title menu, **Device destinations** shows a checkable list of available playback devices. Uncheck a device to hide its node and wires without interrupting playback or removing filters; visibility is saved by device ID in audio-device-visibility.json and restored across restarts.

- Drag a source onto a device to create an actual Audio Monitor filter, initially at 50% gain. Dropping an already-connected source is idempotent. Click a device with a source selected to remove an Aftermarket-created send; existing independently created filters remain read-only.
- Right-click a device for the selected source, or right-click an existing device wire, to edit gain (0–100%), pan (−100% to +100%), and delay (0–10000 ms). A wire intersection offers source/destination choices rather than silently choosing a route. Each edit writes to the filter's OBS settings. **Mute independent send** preserves the chosen gain while setting the actual filter gain to zero; changing gain while muted updates the value restored on unmute. The mute survives automatic filter re-enabling on scene activation. Muted and disabled sends retain their dashed wires. Independent filter enable and other advanced settings remain available in OBS Filters. No native fader, track mask or monitoring mode is changed by these edits.
- Sends are real scene-collection filters and survive Aftermarket UI recovery or unload. Use Remove independent send or OBS Filters to remove them. Existing linked or source-mute-linked filters are not changed through these parameter editors. Offline/unlisted devices and plugin-specific advanced destinations may still be managed through OBS Filters.
- An independent send may be audible even when the source is muted on the native mixer. Aftermarket starts new sends in Audio Monitor's inactive-source mute mode and leaves native source mute linking disabled. Direct matching output-capture device loops are rejected when identifiable; other feedback paths are possible. Avoid routing captured desktop audio back into its capture device. Device nodes do not claim to measure the physical output signal.

**Native mixer title and bottom control:** After **Collapse/Expand**, **Pop out**, and **Close**, the **vertical three-dot button in the genuine OBS dock title** opens the pan/sync presentation setting and the original **hidden sources, mixer orientation, Advanced Audio Properties and Mixer options** actions, plus a **Channel settings** submenu with per-source native Pan and Sync editors. The native footer is consolidated into a single row when its controls can be recognized: layout and Advanced Audio Properties icons sit beside AudioBus and the loudness indicators. The hidden-source count and Options button are removed from the visible footer; their actions remain available in the title overflow. Mixer options opens OBS’s current original popup, including its native checkbox controls. Floating or cramped docks without a usable header menu expose a small three-dot fallback in the same footer. Unrecognized native toolbars retain the existing behavior. The interactive **AudioBus** button lives at the dock's bottom edge beside the optional loudness dots and switches between mixer and routing pages, never stacking the entire routing graph below OBS. Dock icons, native titles and drag behavior remain native; undock and close actions are now consolidated into the header overflow when available.

![Earlier mixer layout with the AudioBus switch at the bottom](screenshots/readme/audiohub-bottom-switch.webp)

![Alternate routing view opened by the bottom switch](screenshots/readme/audiohub-routing-view.webp)

![Native title-bar three-dot settings menu](screenshots/readme/audiohub-title-settings.webp)

**Controls within the mixer:** Outside compact rotary mode, Pan and Sync offset remain horizontally aligned in one compact row per OBS source. Narrow vertical strips with adjustment knobs disabled use a pan dial and a precise millisecond spinner; supported side-by-side channels with adjustment knobs enabled use both compact dials. In supported horizontal rotary channels, the two dials instead occupy the right side opposite mute and monitoring, as shown above. Pan maps to native OBS balance (0 = left, 50 = center, 100 = right), with mono pan disabled; the relative sync encoder covers the same ±999999 ms range as the precise editor without an angular end stop. The vertical fader/meter geometry stays native — no compression is needed when the patchbay uses a separate page. No fader, mute button, source identity or monitoring state is replaced.

Pan and sync are read from and written to the same source properties shown in **Advanced Audio Properties**. Adjustments request a debounced OBS project save; the separate atomic `plugin_config/aftermarket/front-audio-controls.json` holds the slider/knob presentation preference, automatic grid toggle and saved channel UUID ordering. External source changes are read back while the dock is visible, and all additional widgets detach cleanly.

Mixer identity uses an initial exact, unambiguous source-name match, then
anchors that native channel widget to its UUID. Renaming the same source
retains the binding; a missing, ambiguous or mismatched name suppresses
the affected controls instead of silently binding the widget to another
source. Pan and sync edits revalidate the live match before writing.
Managed mixer audio-meter probes use the anchored UUID and refuse
unresolved bindings, rather than falling back to a name. Unmanaged
legacy widgets can still use a unique exact name for read-only metering.
Stock OBS does not expose a public native channel-to-source UUID getter
through Qt; initial matching (including a newly constructed channel) is
therefore not authoritative UUID discovery. No layout-order inference or
private memory access is used.

**Monitoring note:** the physical Monitor Device is selected under **OBS Settings → Audio → Advanced**. Routing a source to an already-captured monitor device can cause echo/feedback. On OBS32, Monitor Only suppresses normal program output even if track assignments remain enabled. OBS33 removed this native mode; monitoring is on or off, independently of output track assignments. Native OBS monitoring still uses that one device. Independent device sends, when available, use the optional Audio Monitor backend; Aftermarket performs no arbitrary DSP/bus routing. With many sources, the diagram can still scroll.

### Patchbay routing diagnostics

The **AudioBus** routing view exposes native OBS tracks 1–6 and monitoring, plus optional independent device sends.
Source tooltips distinguish muted, disabled, OBS-inactive, silent and unknown
signal states. Measured activity drives the palette-derived node outlines;
selection takes precedence. OBS's audio-active flag alone does not prove
audibility, and a highlighted output does not establish that physical sound
is reaching a monitor device.

Hovering and inspecting do not modify routes. Explicit track clicks, source
drags and monitoring controls edit native OBS routing. Aftermarket does not
inspect or modify atkAudio PluginHost2 graphs or VST chains. Independent device sends are managed only via Audio Monitor filters.

### Rotary mixer knobs

Double-click the main gain knob to restore unity (0 dB), pan to restore
center (50%), or sync to clear the offset (0 ms). Middle-button dragging
remains available. Right-click the gain knob to open the original OBS
channel context menu with an added reset action; pan has a reset menu and
sync retains its precise millisecond editor alongside reset. Locked gain
and disabled mono pan are not reset. The native gain menu augmentation
is scoped to the supported OBS mixer popup; unrelated menus are untouched.


Open **Tools → Aftermarket → Workspace → Mixer** and check
**Replace mixer faders with knobs**. Enable All mixer sources to replace every
mixer fader, or select specific sources in the checklist (e.g.
`Mic; Music`). Apply without restarting OBS. For now this is limited to mixer
sliders, not seek bars or arbitrary settings controls.

Click and drag a knob up/right to increase volume, down/left to decrease.
There is no value jump on initial press. The original QSlider stays in the
layout and owns range, tracking, value, slider signals, focus, and existing
keyboard/wheel behavior. Its native paint is suppressed while a mouse-transparent
child draws a rotary ring and pointer. Enough minimum size is requested to
fit the knob, subject to the native maximum and surrounding layout constraints.

Knobs work independently of Enable gradient tracks, using native palette colors.
With Sliders and gradient tracks enabled, the ring uses the same configured
palette, motion and optional per-source audio-reactivity as faders.
Toggle knobs off to restore the native slider and its original size constraints
where those have not been changed by another owner. The current volume is preserved.

```json
{
  "knobs": true,
  "knobSources": ["Mic", "Music"]
}
```

Merge these keys into the existing gradient object. Source names are scoped
exactly, not durable source UUIDs; the text UI uses semicolons as delimiters.

[Earlier mixed knob/fader verification](screenshots/knob-mixer.png).

Verified in isolated OBS 32.2.0 with Colorway Rosé Pine: Tone test switched to
a knob, Silent test remained a fader; the reactive ring animated (242 changed
pixels, silent fader zero); native volume moved from -12.0 dB to -3.5 dB after
a drag; disabling knobs restored the slider at -3.5 dB. Qt regressions cover
target selection, slider signals, programmatic updates, native key handling,
invalid config and restoration. Subsequent isolated native tests cover both mixer orientations, compact layout, relative drag, reset actions and narrow channel geometry. Broader live rename/rebuild and theme-switch combinations remain unqualified.

### Integrated knob meters

Knob-enabled mixer channels now default to a combined rotary control rather
than a knob alongside a tall native meter. The inner ring shows gain, the
outer ring shows actual peak dB from the source's libobs volmeter. Metering
continues even with decorative Motion disabled. Native nominal, warning and
error colors are reused, with -60 to 0 dB scale, -20/-9 dB thresholds, a
one-second peak marker, clip flash and 30 dB/s release.

![Integrated peak rings on the actual OBS mixer](screenshots/readme/mixer-rings.png)

The native meter is hidden only when paired with the supported knob and
source can be resolved. It is restored if the binding is unavailable or
the effect is disabled. Disable **Integrate peak meter into knob** in
Tools → Aftermarket → Workspace → Mixer to retain the full native meter.
The corresponding JSON key is `gradient.knobMeters` (default true).
The compact control requests a 68-pixel minimum and 76-pixel maximum height
subject to native constraints. The OBS setting for sample/true peak is used.

This is a combined maximum-channel peak display, not a reproduction of the
full multichannel OBS meter, magnitude and input-peak indicators. Use the
native meter for detailed stereo/monitoring work, particularly when checking
levels against the scale or custom threshold settings. The ring does not
modify source gain; the existing inner gain control continues to operate the
original slider. Real vertical mixer verification: one selected knob
replaced only its paired meter, mute cleared the outer ring without moving
gain, both knobs could be selected, and dragging changed the real dB label
from -1.9 to 0.0 dB. Live disable restored the original meter.
The meter scale remains visible at silence and mute, using dimmed native zone colors. Horizontal and vertical layouts have been exercised in isolated OBS, including switching orientation; theme-driven slider size changes are reconciled. Source renaming/rebuilding remain open.

### Audio-reactive mixer effects

In **Tools → Aftermarket → Workspace**, enable gradient tracks on Gradients, then open Mixer and enable
**Audio-reactive mixer gradients**, and optionally **Pulse native meter colors**.
Enable Motion in the Workspace. The effects are opt-in and can be toggled live.

- Each mixer fader follows its own source's libobs magnitude, not the global
  clock or another channel. Audio energy accelerates gradient flow and raises
  brightness; silence or mute brings the effect to rest. The native slider
  position and volume never change.
- The native meter's nominal foreground color responds to the same envelope
  by brightening its current theme color. This is a color modulation, not a
  replacement meter renderer. Warning, clipping, disabled colors, magnitude
  and peak-hold geometry remain under OBS control.
- Non-mixer sliders and progress bars retain the time-driven gradient behavior.

The exponential envelope uses 55 ms attack and 220 ms release.
Audio callbacks publish only a numeric magnitude and timestamp; no waveforms
are retained and no audio is sent anywhere. Source identity is matched to the
full current VolumeName button label; weak source references are revalidated.
No private OBS object offsets or ABI casts are used. The animation frame path reads atomic envelopes and cached source metadata; a separate 100 ms GUI maintenance timer resolves identities, updates mute/active state and meter configuration, and attaches at most four new probes per tick. Initial attachment is deferred and mute changes may take a maintenance tick to appear in the decoration. Probes are released after the associated controls stop requesting levels, or when the effects are disabled.

Add these keys to an existing gradient object:

```json
{
  "audioReactive": true,
  "meters": true
}
```

[Reactive mixer verification: tone and silent sources](screenshots/audio-reactive.png).

Verified with real OBS 32.2.0, Colorway Rosé Pine, two isolated media sources
and no active recording or streaming: 1218 changed pixels on the tone fader
versus zero on the silent fader. Turning Motion off restored the native meter
nominal color (325 changed pixels); sampled warning/clip and silent-meter regions
were unchanged. Native mute stopped the tone fader effect after release.
The Qt tests also verify independent envelopes, unchanged slider values, theme
base updates and configuration persistence. This first slice is magnitude-driven,
not beat detection or FFT. OBS named-token resolution and full gradient painting
inside meter bars remain future work.

### Animated gradient tracks

Open **Tools → Aftermarket → Workspace → Gradients**. Turn on **Enable gradient tracks**, select sliders, progress bars and/or dock header gradients, choose an animation, and apply. Enable the Workspace's global **Motion** toggle for flowing gradients. The defaults leave existing configurations untouched.

- Sliders and media seek bars: gradient follows native slider position, including vertical faders, inverted appearance and right-to-left geometry. The native thumb and input stay intact.
- Determinate progress bars: fill follows the widget's actual range and value; text-bearing bars use a thin accent strip to preserve native text. Indeterminate, empty, hidden and disabled tracks are not painted.
- Dock titlebar accents: a two-logical-pixel gradient underline on supported standalone native dock titles (not titlebar tabs). The original title, glyphs, menu controls and drag targets are unchanged. Floating, vertical and custom titlebars are excluded.
- **Gradient dock headers:** a subtle full-width palette-derived background wash, using the same animation, colors, loop duration and Motion preference. Native title lettering and child controls are retained. Full-header mode takes precedence over the underline if both are selected. Find it in Gradients in Workspace or Gradients in OBS Settings → Aftermarket. Off by default. **Titlebar strength** ranges from 0–300%; 100% retains the original light tint, 200% is full opacity, and 200–300% increases palette saturation and value contrast subject to title readability. Existing values through 200% are unchanged.
- **Dither gradients:** optional stationary rounding of high-precision gradient colors at physical-pixel resolution, reducing visible 8-bit bands. In the dedicated Dithering group in both gradient editors, **Strength** (0–100%, default 100%) controls the threshold spread; 0% bypasses dithering entirely. **Pattern** selects Ordered 8 × 8 (original default), Ordered 4 × 4, Ordered 2 × 2 or Static noise (a deterministic per-pixel hash, not frame-varying noise). **Pixel size** (1–16 physical pixels, default 1) scales each threshold cell independently of the matrix and gradient size. For example, Ordered 4 × 4 at 3 px repeats every 12 physical pixels. Gradient interpolation and text stay at native resolution; only the rounding thresholds become coarser. The draft palette preview uses the same settings. The saved keys are `gradient.ditherColorStep`, `gradient.ditherPixelSize`, `gradient.ditherStrength` and `gradient.ditherPattern` (`bayer8`, `bayer4`, `bayer2`, `noise`). **Color step** (1–32, default 8) sets the separation of quantized channel levels. 1 restores the original nearly invisible debanding, 8–16 gives a visible pattern, and 24–32 produces stronger retro color reduction. Existing configurations with dithering enabled and no explicit color step now use 8. Disabled dithering is unchanged. Applies to linear and spatial tracks, gain rings, progress accents and dock headers (including active dock tabs). Full-header tint is dithered after blending and before drawing the native text. Off by default (`gradient.dither: false`); at color step 1, solid integer colors remain unchanged; larger steps deliberately quantize intermediate colors. Very large surfaces fall back to the original renderer to bound the extra work. Subtle accents can lose some of the effect during subsequent alpha blending. Native meters and the stream output are unaffected.
- Colors: leave blank for the native palette, or specify 2–6 opaque colors separated by commas. Loop duration is adjustable from 400–60000 ms. **Gradient size** (50–400%, default 100%) controls spatial scale independently of duration. Higher values give broad color regions and less variation across each surface; lower values show more detail. Try 200–300% for subtle flows. The ring renderer blends cyclic harmonics to avoid an angular seam at non-default sizes. For organic motion, try a slower 8000–20000 ms loop.
- Animation: **Flow** (existing behavior), **Reverse flow**, **Ping-pong**, **Breathing** (stationary gradient with changing brightness), **Shimmer** (a narrow sweeping highlight using the first two palette colors), **Drift** (soft, varying-speed travel), **Aurora** (overlapping waves that stretch and compress color ribbons), **Tide** (gentle swaying and expansion), **Bloom** (broad color regions that spread and dissolve), **Orbit** (moving radial color pools), **Nebula** (independently moving, merging color clouds), **Vortex** (a rotating spiral), **Ripple** (expanding circular waves), or **Static** (no decorative animation). The spatial styles vary across both axes, with seamless temporal loops; use full dock headers to see the most depth. Thin tracks and accents show a compressed version of the field. They share bounded, cached 96×48 color fields on the existing motion clock. The four organic band styles use smooth cyclic palette interpolation and continuous periodic motion, rather than a rigidly translated stripe. The palette preview shows a still sample of the selected style; use Apply to see motion on enabled surfaces. The pattern applies to slider fills, progress accents, rotary gain rings and title accents together; it does not change the native meter scale or actual values.

Both Workspace → Gradients and OBS Settings → Aftermarket → Gradients expose the same surface and palette options. Title accents default off; old configurations keep Flow. The master gradient and Motion switches still apply. Static stops decorative phase updates even with Motion on; integrated peak meters and separately enabled native meter color effects remain independent.

```json
{
  "enabled": true,
  "motion": true,
  "gradient": {
    "enabled": true,
    "sliders": true,
    "progress": true,
    "titlebars": true,
    "pattern": "shimmer",
    "period": 1800,
    "colors": ["#31748f", "#c4a7e7", "#9ccfd8"]
  },
  "rules": []
}
```

Edit just the gradient and motion fields in an existing file to preserve your menu rules. The Workspace merges settings into the existing file, atomically. Changes apply without a theme reload or restart; the rules watcher also reloads valid external edits. Motion off freezes the gradient; gradient off removes the decoration entirely.

The overlay derives groove, thumb and progress content rectangles from Qt's actual style geometry. Slider gradients extend to the native thumb center, preserving the actual handle silhouette instead of leaving a rounded gap before it. A cached native-paint comparison covers the exposed page around the thumb; solid-color antialiased edges are recomposited over the animated fill. Ambiguous custom handle pixels remain native. It uses seamless repeated gradients and one shared 30 Hz timer, which stops when no visible animated tracks, title accents or active meter consumers require it. It never writes slider values or changes the stream compositor.

![Gradient tracks on actual OBS color correction filter sliders](screenshots/readme/gradient-thumb-join.png)

[Earlier media seek and fader verification](screenshots/gradient-tracks.png).

Verified in an isolated OBS 32.2.0 session with Colorway Rosé Pine, native media playback and mixer fader. Both tracks' pixels changed while paused elapsed text stayed fixed; native seeking updated playback position. Live motion-disable made the pixels stable, and live gradient-disable restored the native appearance. Qt regression tests cover progress bars, vertical and inverted sliders, stylesheet geometry, invalid configuration and reduced motion. Progress bars were tested in Qt, not a specific OBS progress dialog. Custom-drawn controls that are not QSlider/QProgressBar are outside this slice.

## Menus and rules

### Tooltip width

Under **Workspace → Menus & widgets → Maximum tooltip width**, choose
160–640 logical pixels (20 px increments), or **Native (unlimited)**.
The default is 360 px, including older configurations without this setting.
The same setting is in **OBS Settings → Aftermarket → Menus** (Apply or OK
to save; Cancel discards changes).

Aftermarket constrains the existing Qt tooltip window and wraps its text,
keeping native fonts, colors, rich-text formatting, positioning behavior and
original source tooltip content. Short tooltips remain naturally sized.
The selected width is also constrained by available monitor width. The
event-driven adapter uses no polling or new animation clock. Emergency
restore and disabling the setting release the constraint. Changes saved in
Workspace or rules.json apply to subsequent tooltips without restarting OBS.

This covers standard Qt widget tooltips, including ordinary native menu and
item-view hints that use QToolTip. Browser-rendered tooltips and custom
plugin popup windows are not changed. Fixed-width embedded HTML content
may not reflow, and very long text can exceed the available screen height.
The JSON setting is `"tooltipWidth": 360` (0 for native behavior).

### Compact menus

Long *choice lists*, such as the Add Filter menu, use tighter rows and
balanced, visible columns, typically aiming for about 340 logical pixels in
height. The regular OBS **Source context menu stays a single column** with
compact spacing, preserving its familiar command layout. No commands are
automatically moved behind another menu. If a list cannot fit within the
available screen space, native navigation remains available. Expanded columns
keep the popup anchored to the control that opened it, flipping above or to
the left when needed rather than inheriting the original narrow menu position.
The opening monitor and native action hit targets are preserved. Menus
with any visible submenu, including an explicitly generated More actions
page, retain native layout and compact spacing instead of being split
by Aftermarket. A child menu containing only flat choices can still use
compact columns independently. Very tall hierarchical menus use Qt's
native overflow behavior.

| Source menu | Filter picker |
| --- | --- |
| ![Compact single-column source context menu](screenshots/readme/menu-source-single.png) | ![All 18 effect filters in two columns](screenshots/readme/filter-columns.png) |

Use **Tools → Aftermarket → Workspace → Compact menus** to enable or disable
the layout (enabled by default). Pick a particular action and check
**Move to More actions** only if you want that specific command tucked
away. Placement rules are stored independently in the root-level
`menuOverflow` array; existing icon rules are unaffected. Capture the action
again in More actions and uncheck it to restore its normal placement.

For OBS Appearance settings, the Theme and Style combo boxes with at least
16 choices open a searchable, scrollable grid; all choices remain present
until the user deliberately filters them. Long theme names use the full
allocated grid-cell width rather than being clipped to their intrinsic label
size; titles exceeding screen-constrained cells still have tooltips. Selection
commits to the original combo box's model. Unrelated and editable combo boxes
are left unchanged.

The native column adapter can be built for Qt 6.4.2 or 6.10.2 with the corresponding private development
headers (on Debian/Ubuntu, qt6-base-private-dev) and requires a matching
runtime version. Other versions fall back to compact native rows rather
than accessing mismatched private layout data. Short menus, embedded
widget actions and tear-off menus keep their native layout. The active
theme supplies colors and type.

![Real two-column Filters Add submenu aligned beside its parent](screenshots/readme/filter-submenu-anchored.webp)

### Context-menu actions

Aftermarket can now customize the **contents** of a native context menu,
rather than only its appearance. Open **Tools → Aftermarket → Workspace**, pick
the target menu, then use the **Menus & widgets** page:

- **Hide this default entry** removes that selected command only from
  matching popup menus. The actual OBS QAction, its signals, and its original
  state are preserved. The entry returns when the rule is removed.
- **Add custom…** creates a labelled entry with an optional icon, an
  executable, and an argument list. These entries appear at the bottom of
  the captured menu and execute only when selected.
- **Manage entries…** edits or removes custom entries and restores hidden
  defaults. **Show all menu changes** works even with no menu captured, so
  it remains a recovery path if every entry was hidden.

The editor scopes changes to the captured menu by its native object name
when available, or by observed action labels for anonymous menus.
Unchecking **Apply only to this menu** while hiding a native entry permits
an explicitly broader match. No original OBS action is deleted.

Custom commands invoke the specified executable directly with its argument
list, **without automatically launching a shell or substituting selection
values**. Enter trusted commands only. Example excerpt (merge into your
existing `rules.json`; do not replace the entire file):

```json
{
  "menuHidden": [
    {"text": "Remove", "menuContains": ["Add Source", "Open Source Projector"]}
  ],
  "menuCustom": [
    {
      "id": "open-my-tools",
      "label": "Open my tools",
      "program": "xdg-open",
      "args": ["/home/me/tools"],
      "menuContains": ["Add Source", "Open Source Projector"],
      "icon": "monitor"
    }
  ]
}
```

These keys are added to the existing `rules.json`; they do not replace the
original `rules`, `menuOverflow`, or gradient settings. Add commands from
the Workspace to generate unique IDs automatically.

| Customized native menu | Recover or edit saved entries |
| --- | --- |
| ![OBS source menu with a custom command and a hidden default](screenshots/readme/menu-custom-actions.png) | ![Manage hidden native actions and custom entries](screenshots/readme/menu-actions-manager.png) |

**Current scope:** native QMenu actions, scoped hiding, and direct executable
custom entries. The Workspace can browse nested native submenus, but custom
entries are appended to the captured menu rather than placed into new nested
groups. Ordering custom commands, selection/source argument placeholders, and
importing external menu-action definitions are not yet implemented. Native
menus containing embedded widget actions are excluded from the default removal
layout for safety.

### Submenu inspection and selected choices

In **Tools → Aftermarket → Workspace → Menus & widgets**, check **List submenu
items** to expand a captured menu into a browsable tree. It includes
currently available nested actions, checked states, disabled rows,
separators, and OBS's color-preset buttons. Leave it unchecked for the
original concise top-level list. Selecting a nested action retains that
action's own submenu scope when inspecting or saving supported rules.

Enable **Show selected submenu choices** to paint the one explicitly
selected choice in a **right-aligned trailing column**, using the current
theme's link/accent color and parentheses, for example:

- **Scale Filtering** — *(Lanczos)* aligned near the submenu arrow
- **Blending Mode** — *(Normal)* aligned at the same right edge
- **Set Color** — *(Red)* (also supports OBS's eight selected preset swatches)

The toggle is off by default and persists as the root-level
`"showSubmenuSelections": true` option in `rules.json`. The main
QAction labels are **never rewritten** to display values. A transparent
drawing layer adds the current choice independently; native arrows and hit
targets stay functional, and the layer disappears when the menu closes.
Long values are elided as space requires. If a submenu exposes no
unambiguous checked choice, the parent remains unchanged. Dynamically populated submenus
may need to be opened before capturing their full list.

| Selected choices in OBS | Expanded inspector menu tree |
| --- | --- |
| ![Native OBS source menu showing selected color and Lanczos filtering](screenshots/readme/menu-selected-choices.png) | ![Menus & widgets listing nested native menu items and selected color preset](screenshots/readme/inspector-menu-tree.png) |

### Live rules

The file is re-read just before a menu opens. Close and reopen the menu after editing it; there is no OBS restart or theme replacement. Invalid or partially written JSON keeps the last valid rules.

Example of a complete replacement rules file:

```json
{
  "enabled": true,
  "inspect": false,
  "rules": [
    {"text": "Add Source", "icon": "plus", "color": "#90d4a6"},
    {"text": "Filters", "icon": "sliders", "color": "#9cc4f5"},
    {"objectName": "actionRemoveSource", "icon": "trash", "color": "#f08b8b", "replaceExisting": true}
  ]
}
```

- `text`: exact action label, ignoring mnemonic ampersands, trailing ellipses, case, and shortcut suffixes.
- `objectName`: exact Qt action identifier. Prefer it when available; many OBS menu actions are created without one.
- `menuObjectName`: optional exact menu identifier. If both action selectors are provided, both must match. First matching rule wins.
- `menuContains`: optional array of neighboring action labels that must all be visible in the target menu. Used to scope otherwise anonymous popups. Matches normalized labels, not order. This is a contextual heuristic, not a unique persistent menu ID; it may not match after menu layout or language changes.
- `icon`: one of plus, pencil, trash, copy, clipboard, move, order, group, sliders, gear, pointer, monitor, camera, palette, layers, arrow-in, arrow-out, resize.
- `color`: optional literal color; without it the icon uses the menu text palette. Disabled entries are dimmed.
- `replaceExisting`: opt in to covering a pre-existing icon with an invisible slot and our own drawing, then restoring it on close. The stock Remove rule uses this to give destructive actions their own color.
- `inspect`: logs the discovered menu labels and action object names to the ordinary OBS log; turn it off again afterward. `enabled:false` disables painting but inspection can remain enabled.

## Appearance and motion

### Theme-aware typography and selected states

Aftermarket's own controls use a restrained visual hierarchy without
changing the current OBS theme's font family or color palette. The Workspace
uses normal-weight body text and semibold section headings; Studio Mode
labels scale relative to the active font rather than forcing 12px.
Aftermarket-owned selected Studio view buttons and patchbay track switches
use a fine theme-color outline rather than the stronger generic checked
state. Audio cables, selected source borders and drag previews are also
thinner, while their source/track routes remain unchanged.

Compact menus honor the active font's actual line height. **Native OBS
widgets, menus and source list selection remain owned by OBS and its theme.**

![Earlier verified Inspector typography with Colorway (before Workspace consolidation)](screenshots/readme/inspector-typography.webp)

### Theme-aware transform selection

OBS's native selection frame normally uses red borders with square resize
handles. Aftermarket offers **Modern transform frame and handles** in
**OBS Settings → Aftermarket → Appearance**.
This option is **off by default**, follows the native Settings Apply/OK/Cancel
transaction, and behaves independently of gradient tracks and the Motion
toggle once applied.

- Uses the active Qt/Colorway theme's link/accent color for **native selection
  borders**, highlight for crop, and a brighter accent for hover. This uses
  OBS's own accessibility color override rather than coloring rendered video.
- Draws a thin, contrast-backed frame with **rounded corner handles** and
  smaller circular edge handles. Hover gives a stronger fill. It follows live
  source transforms, including ordinary resize and rotation.
- The decoration is a **transparent mouse-through companion window**, not
  another scene renderer and not a replacement for OBS transform events.
  Original native handles still receive every click and drag.
- **Scope:** OBS 32.2.0 on composited Linux/X11 was tested. The rounded
  overlay is deliberately hidden at custom zoom/pan levels when its
  approximate projection cannot be trusted, or when the OBS window is not
  active. A compact **Native handles** indicator beside the preview scaling
  control explains the fallback; choose **Scale to Window** to restore the
  rounded decorations. The native scaling mode must actually be fitted,
  even if a custom zoom happens to report the same rounded percentage.
  Locked or disabled previews hide the decorations as well. Native OBS
  handles remain usable whenever native editing is available. Group transforms and
  other platforms need separate validation.

<details><summary>Important behavior and limitations</summary>

The visible handles are larger, but **OBS's actual mouse hit targets are not
enlarged**. Enlarging them would require changing OBS native selection
hit-testing and is not part of this visual pass. Custom zoom and grouped
sources retain native handles rather than showing misplaced decorations.

The option persists as root-level `"modernTransformFrame": true` in
`rules.json`. While active, the plugin keeps a snapshot of the previous
OBS accessibility colors and restores them when disabled or unloaded,
preserving external edits rather than overwriting them. Existing user
settings are not changed by installation.

</details>

![Actual OBS/Colorway transform frame with a thin accent outline and rounded handles](screenshots/readme/transform-modern.png)

### Motion

Enable **Motion** in **OBS → Settings → Aftermarket → Menus** or from
**Tools → Aftermarket → Workspace**. The same global control governs menu artwork,
dock collapse/expand, AudioBus page switching, existing reactive gradients, and state feedback on Aftermarket-owned dock header, Studio and Action Strip toggle controls.
Motion is off by default, preserving the native immediate behavior until enabled.
For individual menu artwork rules, pick a preset and duration in the Workspace.

- **soft**: fade/slide entrance, modest icon growth on hover.
- **pop**: fade/slide with a more pronounced scale transition.
- **spin**: fade/slide with rotation on hover.
- **fade**: opacity-only entrance, no hover animation.
- **lift**: fade and a short vertical rise, with a slight lift on hover.
- **none**: static icon even when global motion is enabled.

The duration is 60–600 ms (default 160 ms); a capped 9 ms stagger separates successive entrances.
Uncheck Motion for reduced motion. The master switch persists in the rules file;
new UI transitions use the last validated setting without reading the file during animation. Disabling motion settles active menu icons and dock transitions; owned button feedback stops at its next scheduled update. Qt style reduced-motion hints also apply.

**Native dock collapsing and page switching:** When Motion is enabled, using
a dock's **⋮ → Collapse / Expand** (or middle-clicking its native title) eases
the real QDockWidget height over **165 ms**, with its original min/max size
constraints restored after expansion. Layout updates sample elapsed time
in five steps (up to roughly 30 Hz) instead of resizing on every animation
tick. While streaming, recording, replay buffer or virtual camera is active (or a tracked output starts/stops), layout motion is bypassed or settled to the endpoint to avoid repeated native display resize locks. Expanding content becomes visible at the final layout; missed steps
are discarded rather than replayed. Tabbed, floating and custom-title
docks remain governed by the existing native restrictions. Switching between
**Audio Mixer and AudioBus** uses a **210 ms two-sided perspective flip**.
The outgoing face rotates away to its edge; the incoming face rotates in
from the opposite edge. The two bounded snapshots are captured once per
completed flip sequence, then only their immutable pixmaps are transformed with InOutSine
easing. The real destination is selected immediately and the overlay is
click-through. Reversing an active flip retraces the last painted frame using the same snapshots and a reversed elapsed-time clock; the destination is still selected immediately. Hiding, incompatible geometry, resizing or changing the theme discards the overlay. Oversized panels (above 1,048,576 physical pixels) and either
page with separate native/GPU child surfaces switch immediately rather
than substituting a different animation. Native QWidget page roots are
supported by painting inside the destination, without a new native window.

Aftermarket-owned title controls and AudioBus, Studio and Action Strip dock
toggles use short **132 ms** palette-based hover/press/checked feedback,
retargeting from the current value. Dock overflow glyphs remain subtly visible at rest by default, ease to full opacity on header hover/focus, and disappear immediately when no longer eligible; when hover-only overflow is enabled, they ease into view from hidden instead. Ordinary native menu rows, even those without custom icons, gain a short animated leading-edge highlight on mouse or keyboard selection. Only the current and previous row accents are tracked; native selection and activation stay immediate. Menu icons and row accents repaint animated regions at roughly 30 Hz. Tab-switch highlights and mixer flips also limit frame updates to approximately 30 Hz; hidden gradient widgets are skipped by the shared clock. The animation clocks stop when settled or hidden. These
decorations do not resize controls or change their hit targets. Existing OBS
native state and routing are never animated.

Qt widget layout, the two bounded captures and perspective painting
remain on the GUI thread. Frames sample elapsed time; they do not recapture
widgets or replay missed ticks. This preserves the actual flip appearance
without claiming zero GUI latency. No work is moved to OBS's audio or
graphics threads. Native resizing and OBS API maintenance can still contend for shared resources; this is not a guarantee of zero rendering lag under production workloads. Motion off uses immediate state changes.


These are **OBS interface animations**, not OBS's video scene-transition
effects. Aftermarket never invokes or replaces a streaming transition.

```json
{
  "enabled": true,
  "motion": true,
  "rules": [
    {
      "text": "Filters",
      "icon": "sliders",
      "animation": {"preset": "spin", "duration": 220}
    }
  ]
}
```

Icon motion does not move the native menu hit targets. Only the independently drawn icon layer
changes. The renderer caches rasterized SVGs at the display's device pixel ratio, clips
motion to the icon gutter, uses monotonic elapsed time with cubic easing, and stops its
16 ms timer when transitions finish or the menu closes. Hover retargets from its current
value rather than snapping to an endpoint.

[Real OBS icon reveal frames](screenshots/motion-frames.png).

Verified in isolated OBS 32.2.0 with the actual Colorway Rosé Pine theme: GUI enabled
motion, selected spin and a 600 ms duration for Scale Filtering, persisted the scoped
rule, and captured changing icon pixels during both entrance and hover.

## Safety and implementation

### Emergency recovery mode

**Ctrl+Alt+Shift+F12**, while OBS is focused, immediately activates
**Aftermarket safe mode**. This shortcut is captured even when an Aftermarket
popup has keyboard focus. A second path is always available under
**Tools → Aftermarket → Emergency restore** (including inside the hamburger).
Recovery disables Aftermarket's menu decorations, hamburger, gradient/rotary
effects, audio meter tinting, source/scene row colors, collapsible property
groups, alternate dock views, and dock/preview layout enhancements. Original OBS
widgets and actions are restored **without changing scenes, routing or
Aftermarket preferences**. It is not OBS's own *Reset UI* command and does
not reset OBS dock layouts or close the application.

Before changing the UI, recovery writes a separate
`plugin_config/aftermarket/safe-mode.flag` alongside `rules.json`.
On the next OBS startup, the plugin checks this marker and does not apply
customizations, **even if** the settings file is unreadable. Repeated use of
the emergency shortcut cannot accidentally re-enable a broken interface.
After the issue is corrected, choose **Tools → Aftermarket → Resume UI
customizations**. Only successful explicit resume removes the marker; the
original `rules.json` is never rewritten by emergency mode.

If OBS is unable to reach the shortcut because startup fails, create
`safe-mode.flag` in the same plugin configuration folder as `rules.json`
while OBS is closed, then reopen OBS. Remove it or use **Resume** only
when ready to try the customizations again.

The shortcut works within OBS/Qt, not as a system-wide hotkey when another
application is focused. Desktop environments may intercept key combinations;
the Tools action and on-disk marker are alternatives.

### Why this isn't another QSS theme

A global, non-consuming event filter discovers QMenus as they are polished or shown.
Before each popup, matched, ordinary actions receive a transparent icon as a temporary
layout reservation. The actual icon artwork is owned by a mouse-transparent child
widget, painted against the menu's real action geometry. It does not become a native
QAction icon. OBS/Qt still control keyboard navigation, shortcuts, selection, submenus,
and action execution.

On close or unload, original icons and visibility are restored if the reservation
still belongs to us. Existing icons are left alone by default. Separators,
checkable actions and QWidgetActions are not decorated. Unknown actions are untouched.
The extension is local to UI rendering, not the OBS video compositor.

Rules remain declarative JSON; they are not evaluated as scripts. Explicit
`menuCustom` actions are an exception to the original visual-only scope: when
clicked, they launch the configured executable and argument array directly,
without invoking a shell automatically. Only add trusted commands. Aftermarket
does not implement a complete custom menu renderer, custom icon file imports,
general-purpose widget styling, or runtime scripting.

### Verification

- Qt regression test: actual magenta pixels in an offscreen QMenu grab; native icon pixels are transparent; existing and checkable icons preserved; rule hot reload, disabled state, invalid JSON fallback, explicit icon override and restoration, cleanup on unload.
- OBS 32.2.0 isolated Xvfb profile: 22 source context-menu actions augmented, then disabled and re-enabled without restarting OBS. The menu comparison in the [README](../README.md#menus) was recaptured from the actual enabled and disabled popup in a later isolated session.
- Clicked rendered Rename item in the real popup and verified native inline editing. See [native rename receipt](screenshots/native-rename.png).
- Isolated OBS exited via Ctrl+Q. No crash observed. The OBS log reported 3 memory leaks at shutdown; their ownership was not established. No claim of leak-free operation.

Inspector slice verification (same isolated OBS configuration):
- Captured an actual source widget and displayed its ancestry.
- Captured Sources context menu from pointer position, selected Scale Filtering, saved a scoped color override from the GUI, reopened the menu and programmatically counted 12 magenta pixels in the actual popup.
- Removed that exact override from the GUI and confirmed the original broader rule remained.
- Added regression tests for scoped matching, escaped ampersands, snapshot lifetime, preserving unknown root fields and unrelated rules, refusing invalid JSON, duplicate override replacement, real rendered pixels, and GUI rule saves.

Real OBS testing is limited to Linux/X11 with OBS 32.2.0 and Qt 6.4.2, using native themes and Colorway.
The historical developer-only [Qt Commander qualification](ci.md#optional-qt-commander-layout-probe-linux)
exercised an earlier graph-era module in two disposable Colorway profiles. Its fixed toolbar and pixel landmarks require requalification for the current graph.
It verified Command Center hide/restore on resize, source lookup, Sources
dock header geometry, graph/list switching, the floating graph down to a
220 px dock width, wire/grip reorder, native Edit Undo/Redo, invalid
and self-wire rejection, and free placement persistence/reset without
changing processing order. Qt Commander is not needed to use Aftermarket.
After an external native undo/redo, Source Inspector can take its next
750 ms refresh cycle to reflect the change.

Additional themes, DPI scaling, RTL, other platforms and unsupported native widgets need validation. See [CI and package verification](ci.md) for individual runtime receipts and known limitations.

Historical local verification at `f111fbe` (November 25, 2026): **44/44 CTests passed**. Isolated OBS runs
covered responsive source/filter settings, dynamic property reloads, native
mixer reorder and optional device sends, checkpoint capture, Source Dock
pinning and lightweight previews, and the unified Workspace with emergency
recovery during an open checkpoint dialog. Additional native probes cover
property presets and portable filter chains, picker dismissal, bounded dock
motion, mixer reflow and relative sync encoder input. Recent native probes
passed 19/19 narrow mixer checks, 7/7 responsive section checks and 35/35
contextual-note checks (native rows plus inspector/search). The two-sided mixer flip is tested with bounded face captures and painted-frame geometry checks. The installed modules were also
loaded together in a disposable profile; OBS exited normally. No claim is
made that every combination of plugins, source types, hardware or graphics
drivers has been exercised. Optional preview caching is SDR-only and total
GPU savings have not been benchmarked. The earlier hosted failure at `58df432` is historical. All eight platform/SDK jobs passed at `6a91b82` on December 3. See [CI and package verification](ci.md) for the exact verification boundary.

### Disable/remove

Use **Tools → Aftermarket → Emergency restore** for reversible suspension of the plugin UI. Setting `"enabled": false` in rules.json disables rule-driven augmentation; it is not a complete plugin unload. To completely unload,
close OBS and remove just `plugins/aftermarket/bin/64bit/aftermarket.so`
from its user config directory. The rules file can be preserved.

Private notes are shared with Unscene when installed. Edits in either plugin use the same local note file and the native Scenes/Sources badges refresh when it is replaced. Unscene also follows Aftermarket's alternating-row settings by default, with its own independent scene/source enable overrides.

### Conditional performance alerts
Settings → Aftermarket → Appearance → Performance alerts is enabled by default. A compact status-bar button is hidden in normal operation and appears only when newly missed rendering frames, skipped encoding frames, primary stream network drops/reconnects, or sustained resource/connection pressure is detected. OBS counters are read about once per second; old totals and reset counters do not trigger new alerts. CPU/GPU/render budget ≥90% and congestion ≥60% require three high samples. Alerts clear after six non-triggering polls, or sooner if the metric becomes unavailable. Hover or click for current metrics and cumulative frame counters. Network alerts report the primary OBS stream connection, not arbitrary internet outages. Recording disk space is sampled from the active profile’s configured recording directory, including before recording. The default 5 GiB warning threshold can be changed in Performance alerts (1–1000 GiB). Less than that threshold triggers an immediate amber warning, or red below 1 GiB. Actual output impairment (render/encoding lag, reconnects and network drops) uses red; resource pressure uses amber. An optional microphone reminder warns in amber when a configured, enabled, routed global Mic/Aux source is muted while streaming or recording (not paused). It is off by default; intentionally muted inputs are not necessarily a problem.  missing or unreadable directories are unavailable rather than treated as full. The worker rejects stale samples when the recording directory changes. GPU load is the busiest supported adapter (optional NVIDIA NVML on Linux/Windows, Linux DRM gpu_busy_percent); system CPU is available on Linux/Windows. Dedicated VRAM occupancy is reported independently from GPU load: the highest occupancy among supported adapters, with its own adapter label and used/total GiB. NVIDIA NVML memory information (Linux/Windows) and Linux DRM dedicated-VRAM counters are optional; invalid or unsupported readings are unavailable. Occupancy of at least 95% for three consecutive alert polls on the same adapter triggers an amber advisory, not an assertion of memory exhaustion or output impairment. Missing readings and adapter changes clear that metric's alert history. This is device-wide memory usage, not an attribution to OBS, a per-plugin resource budget, or an automatic quality adjustment. Missing metrics display Unavailable, not zero; render budget is a separate metric rather than an inferred GPU utilization. Local resource queries run on a two-second worker cadence without external processes or graphics-context access. Disabling stops sampling and hides the widget. Preferences are saved in health-stats.ini. No automatic dialogs, external network requests, or audio notifications.

Click the alert badge for **Quick triage** actions beneath the metrics:
connection or encoding warnings open Production Output Monitor; rendering,
resource or confirmed media-playback warnings open Plugin Diagnostics;
recording disk warnings open Historical Diagnostics, where Recording health
reviews the active recording destination. Opt-in muted microphone warnings
offer an explicit **Unmute** action with the source name and global Mic/Aux
slot. The action rechecks the current collection filename, slot, UUID, name,
enabled/routed/muted state and active stream or unpaused recording. A stale
target is refused and the status bar reports the result. The alert refreshes
after the action. No microphone is automatically unmuted.

**Alert placement** selects the command field (default), bottom status bar, File/menu bar (top), or both bars. The command field falls back to the status bar when hidden. Top alerts appear immediately before the Settings gear, hide when healthy, and coexist with the optional action strip and compact menu. Both views share one sampler and alert state. Placement applies immediately, persists in health-stats.ini, and leaves the separate enabled preference unchanged. When the native system menu bar cannot host the embedded widget, top placement falls back to the status bar. Clicking a top warning opens its details below the button.

Dock titles use the available native title rectangle, subtracting the actual overflow-button width and one 3px clearance. The decorative icon is reduced or hidden before shortening an otherwise fitting title, with its spacing measured in the current font. Resizing or changing the theme recomputes the displayed title from its complete original name. The middle/end ellipsis preference still determines how truly oversized titles are shortened.

### Restart OBS shortcut
Tools → Aftermarket → Restart OBS… opens a confirmation dialog. Settings → Hotkeys → Aftermarket: Restart OBS lets you assign a keyboard shortcut; no binding is assigned by default. To add a menu-bar button, go to Settings → Aftermarket → Action strip → Configure action-strip buttons… → add an OBS hotkey, search Restart OBS and select the Aftermarket hotkey. Restart refuses while OBS streaming, recording, replay buffer or virtual camera is active, or known stream/record/replay transitions are underway. It requests OBS's normal close and launches the packaged helper only on accepted frontend EXIT; the helper waits for the old process to disappear before launching the same executable. Portable and other retained launch arguments are preserved, but one-shot output starts, profile/collection/scene overrides and minimize-to-tray startup are removed so OBS restores the saved workspace without automatically starting outputs. If shutdown is cancelled or deferred without an accepted EXIT during the request, no restart is armed. Missing helper and Flatpak/AppImage/Snap launches are refused; use the package's normal launcher instead. Native Linux restart verified; Windows and macOS helpers are packaged but runtime verification is outstanding. The helper must be installed alongside the plugin binary.

### Mixer groups

Open the Audio Mixer title overflow → Mixer groups → New group… to name a control selection and choose audio sources. Groups are scoped to the scene collection and use source UUIDs, so renaming a source preserves membership. Mute channels and Unmute channels explicitly set member mute states; native OBS Undo restores the prior individual states. Raise/lower gain by 3 dB preserves relative linear gain ratios; zero remains zero, and a missing member or out-of-range change prevents the whole operation. Batch undo/redo refuses to overwrite externally changed edited values. These are logical controls, not a second audio signal path. Edit or remove the group from its submenu; removing a group leaves all audio source properties unchanged.

Pan and sync edits from Aftermarket controls also participate in native OBS Undo/Redo. A slider or rotary drag produces one history entry; discrete wheel, keyboard, reset and numeric edits produce individual entries. History preserves original native balance and nanosecond sync values, and refuses stale replay after an external edit.

Mixer group actions are searchable in the existing command field (e.g. /Music mute channels). The menu and launcher use one action descriptor table. Command confirmation refuses stale group membership or a changed scene collection.

### Actions supplied by other plugins

Open Command Center and type `/` followed by the source name and action
name. Compatible plugins can advertise local native source actions; for
example Streaming Media Source exposes **Play next queued item**, **Enable
auto-advance**, and **Disable auto-advance** for each media source.
Attached filter actions appear under the public parent / filter path, for example HyperDSP Graph’s Recall preset A or Recall preset B. Moving or detaching the filter invalidates the old command token. Confirm the named action before dispatch. If a source is removed or an
action changes, reopen Command Center. Admission does not guarantee the
provider has completed the action. No additional plugin is required for
ordinary Aftermarket commands, and no shell or WebSocket endpoint is exposed.

**Production monitoring and workspace commands:** Search Command Center for
**Production output monitor** to inspect outputs without changing their state.
The monitor reports bounded output history, throughput, dropped-frame deltas
and available canvas/encoder associations. Search **Switch workspace: …**
to restore a saved named layout or **Undo workspace switch** to reverse it.
The production Linux build and 53 CTests passed at the implementation checkpoint;
live-output behavior and full interactive desktop coverage remain unqualified.

**Optional atkAudio integration:** When [atkAudio Plugin for OBS](https://github.com/atkAudio/PluginForObsRelease/)
is installed and its filter is already attached to a public OBS source,
search Command Center for /Open atkAudio filter graph (PluginHost2),
/Open atkAudio plugin settings (PluginHost), or /Open atkAudio device settings
(DeviceIo / DeviceIo2). Select the parent/filter path and confirm. Aftermarket
invokes only the reviewed, visible, enabled native editor-open property
button on that exact instance. It never creates a filter, changes routing,
scans plugins, or starts audio. The plugin is optional; there are no commands
when the matching instance or property is absent. The third-party editor
remains responsible for its own controls and lifecycle. No JUCE or atkAudio
code is linked into Aftermarket.

The PluginHost2 path was verified with installed atkAudio 0.36.1 in
isolated Linux OBS 32.2.0. The other three source IDs are covered by the
same allowlisted property adapter, but their actual editors and newer
atkAudio releases have not been runtime-qualified.

### Plugin diagnostics

Tools → Aftermarket → Plugin diagnostics opens a native, modeless
dashboard. The summary separates device-wide VRAM (the existing
Performance alerts resource sampler, unavailable when disabled or
stale) from Renderloom's shared logical cache reservation and limit.
Individual instances show metric names, lifetime event counts or
logical texture bytes, a visible Status column (with the full status in
tooltips), and
counter changes since the previous refresh. Refresh is manual by
default; Live (1 s) opts into polling only while the window is shown.
Copy report copies the current sample and deltas. Closing the window,
changing scene collections or suspending Aftermarket stops sampling
and releases the dashboard. No history is saved.

Counters are compared using OBS weak source lifetime identities, not
names. First samples, unavailable readings, counter decreases and
disabled-instance transitions have no comparable delta. Logical bytes
are not counters and show no delta. The interval is actual elapsed
time between refreshes, not a guarantee of fixed scheduling. Existing
table cells are reused on refresh. Inactive filters may have older
telemetry; automatic sampling never alters settings, flushes caches,
enters graphics or estimates GPU-time savings from counter changes.

Inference status is read-only. Sight reports the applied backend, load
phase, recent/quiet/running/slow/error health, last measured inference
latency, successes and failures since the model request, and the reported
load error (including shared admission or pending-marker failures).
Sound DAC/DAC44 show waiting for GPU admission, loading, ready, suspended
or error, processed hops and configured delay; DDSP and RVC also report
worker recovery counters. The generator exposes its existing running and
context-loaded status and frame count. These are producer observations,
not fresh GPU probes. Quiet can mean idle; configured delay is not a
measured end-to-end latency. An unavailable producer is not a failed model.

DAC44 also exposes lifetime input overflows, wet underruns, wet
overflows and timestamp gaps. The Status column includes the last
classified transport failure, stage, elapsed time, request sequence,
transferred bytes, errno, warm/live phase and model revision when
available. This is historical evidence: a ready source can retain a
previous failure after retry. Hover over Status for the complete text.
A deadline observation does not prove GPU saturation. Missing or invalid
history is unavailable, distinct from no recorded failure. Sight Cutout
reports lifetime audio-pressure skips and their refresh deltas. These
count dropped captured frames under the opt-in cadence cap, not current
pressure state, GPU time saved, or audio deadline protection.
The optional `sight_longpipe_warp_admission_v1` procedure adds lifetime
warp lease retry attempts, warps recovered by retry, and busy lease CPU
fallbacks. They distinguish actual retry events from memory denials and
are scoped to each producer instance. Values are independent reads, not
a transactional snapshot; zero means no recorded event, not a guarantee
of successful CUDA execution. Older or malformed producer data is shown
as unavailable.
Reset counters may establish a new baseline; an unseen reload between
samples can make a delta incomparable even if the new count is larger.
Select a failed supported model row and click **Retry selected model**
for an explicit worker-side retry. This supports tracking, native diffusion generator/live filter, and Sound
DAC/DAC44/DDSP/RVC. Healthy, loading, suspended, disabled and unavailable
sources do not offer recovery. An interrupted RTMW or native diffusion initialization needs
separate confirmation; the producer re-arms only the exact blocked model
identity under its existing exclusive lock, without deleting the marker
or overriding an active load. A stale revision, changed source, or changed
confirmation requirement is refused. Accepted means queued, not recovered;
watch the status for the outcome. Other plugins remain read-only. The older manual marker procedure remains a fallback.

Supported versioned public procedure contracts:

- Sight sketch, depth, cutout and tracking filters: `sight_inference_status_v1`.
- Sight generator: `sight_generator_stats_v1`.
- Sight Live Diffusion: `sight_native_sd_live_status_v1` (displayed sequence, requested device, residency and reported failure).
- Sound DAC/DAC44: `sound_dac_native_v1`, `sound_dac44_native_v1`.
  DAC44 optional `sound_dac44_pipeline_faults_v1` and
  `sound_dac44_transport_failure_v1` expose counters and retained
  failure history.
- Sound DDSP/RVC: `sound_ddsp_status_v1`, `sound_ddsp_recovery_v1`,
  `sound_rvc_native_v1`, `sound_rvc_recovery_v1`.

- Renderloom: `renderloom_cache_status_v2` and
  `renderloom_cache_budget_v1`: hits, captures, bypasses, logical
  texture bytes and one shared budget.
- Sight unified tracking: `sight_tracking_capture_stats_v1` and
  `sight_tracking_shared_capture_stats_v1`: submitted captures,
  buffer growths, direct/shared/resampled captures, full-resolution renders.
- Sight Cutout: `sight_longpipe_warp_stats_v1`: completed CUDA/CPU
  motion-flow warps and explicitly reported VRAM admission denials.
  These are lifetime counters, not stationary blends or total GPU
  memory. Older Sight modules show unavailable; a newer module paired
  with an older sidecar may not identify specific VRAM denials.
  Optional `sight_longpipe_audio_pressure_v1` counts cadence skips.
- HyperShaderFX: `hypershader_mp_capture_stats_v1`: busy capture
  skips, staging requests and submissions.
- EmuLensFX: `emulens_resource_stats_v1`: retained common targets.

Only known source IDs and types are queried. Strong references are
released after collection; the preceding bounded snapshot retains
weak identities only. Renderloom and tracking/optics lists each cap
at 128 instances and report truncation. Missing or malformed
procedure results are unavailable, not synthesized zeros. Every
plugin is optional. Counters are independent readings, not an
atomic multi-plugin snapshot, driver VRAM totals or a shared
cross-plugin allocation limit.

Local Linux qualification: full CTest 57/57. The native dashboard
probe (`tests/native/run-diagnostics-dashboard.sh`) passed 11 checks
in isolated OBS with the actual compiled Renderloom module and a
Sight counter fixture: menu entry, modeless singleton, unavailable
group, manual delta, optional live delta and destruction without
further sampling. OBS exited zero with no reported libobs leaks.
The previous native Renderloom integration
(`LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a build/plugin-diagnostics-test /path/to/renderloom.so`)
also passed a 16 KiB cache reservation and disabled instance check.
The production integration probe
(`tests/native/run-diagnostics-production.sh`) loads actual compiled
Aftermarket, Renderloom, Sight, HyperShaderFX and EmuLensFX modules
in one isolated OBS profile, with four independent image sources.
Supply local module/data/model paths using the DIAG_* environment
variables in the script. HyperShaderFX's test shader is copied inside
its isolated data root to satisfy canonical-path checks; models are
reused locally. No provider counters are simulated.

The Linux software-OpenGL run passed 10/10 checks, including real
Renderloom cache hits, Sight captures and shared-image capture,
HyperShaderFX ONNX inference submissions, EmuLensFX compatible-mode
reuse, and dashboard rows/deltas. Sight emitted 478 face landmarks.
At readiness the native counters were 28 cache hits, 29 Sight
captures (28 shared), 54 HyperShaderFX submissions and two retained
optical targets; the subsequent dashboard interval showed +26 cache
hits, +26 Sight captures, +52 shader submissions and zero additional
optical reuse events. The screenshot showed a 1 MiB logical
Renderloom reservation out of 256 MiB. OBS exited zero and reported
zero libobs leaks. This qualifies the combined telemetry path with
these builds, not all effect combinations, physical-GPU performance,
cross-platform compatibility or streaming overhead.

The EmuLensFX instance additionally reports **Owned color textures**
via the optional `mqr_texture_memory_v1(out int owned_color_bytes)`
contract. This is a logical byte gauge, not a lifetime event count:
the Change column remains blank (—). Missing or negative values
are unavailable. The producer counts actual owned single-level
uncompressed color textures, excluding borrowed textures, driver
overhead, temporary allocations and non-texture GPU resources.
The displayed value is the last allocation snapshot, not physical
VRAM usage. Other plugins can adopt this contract independently.

The updated production dashboard probe passed 11/11 checks with
all four production producers, including a 512-square EmuLensFX
instance reporting 2162688 bytes (2.1 MiB). All 57 Aftermarket
CTest regressions passed, including the invalid-value case.
No global allocation budget or automatic throttling is implied.

#### Reproduce the dashboard qualification

Build the matching native modules locally, then run the Aftermarket
CTest suite. For native frontend checks use
`tests/native/run-diagnostics-dashboard.sh build/aftermarket.so /path/to/renderloom.so`.
For the production probe, set the required `DIAG_SIGHT_MODULE`,
`DIAG_SIGHT_DATA`, `DIAG_HS_MODULE`, `DIAG_HS_DATA`,
`DIAG_EMULENS_MODULE`, `DIAG_EMULENS_DATA`, `DIAG_FACE`,
`DIAG_FACE_MODEL`, `DIAG_MP_RUNTIME` and `DIAG_SHADER_REL`
environment variables to local artifacts and run
`tests/native/run-diagnostics-production.sh build/aftermarket.so /path/to/renderloom.so`.
The probe stages isolated plugin modules and user configuration,
does not download models or edit the active OBS profile, and checks
the four production providers and the optical memory gauge. For
hosts with unrelated system plugins, the optional
`OBS_TEST_SYSTEM_PLUGIN_DIR` and `OBS_TEST_SYSTEM_PLUGIN_TARGET`
settings isolate the stock plugin directory using bubblewrap.
The 57/57 CTest and 11/11 production results are checkpoint-specific;
later graph-only qualification does not substitute for a new
multi-module run. Streaming load, physical GPU timing, and
cross-platform behavior remain open. No global GPU budget is enforced.

RVC diagnostic rows optionally show a classified current worker fault when using an updated Sound module and native helper: insufficient CUDA memory headroom, CUDA runtime/query, model initialization, inference, startup/inference deadline, transport or worker failure. Older helpers may only report an unspecified exit. This identifies observed failure conditions, not proof of a GPU contention root cause.

RVC rows on updated Sound builds show input overflows, wet underruns, wet overflows and timestamp gaps as lifetime counts. A separately labeled last pipeline fault may remain visible after successful recovery; a Ready source is not necessarily currently failing. Legacy or malformed telemetry is unavailable rather than zero.

Experimental Sound RVC Streaming sources appear separately from legacy Sound RVC. Their own versioned status, fault, recovery and pipeline counters show the configured 450 ms delay, processed hops and fault history, with the same explicit retry gate. No conversion between legacy and streaming model settings is implied.

When Unscene exposes its optional thumbnail service, Add existing prefers the shared UUID-keyed cached snapshots for visible rows, including inactive sources captured while outputs are idle. The native OBS card thumbnail remains the fallback if Unscene is absent or has no cached image. Aftermarket does not run an additional capture scheduler.
