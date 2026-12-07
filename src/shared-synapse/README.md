# Synapse shared SDK snapshots

`render_pressure_v1.hpp` is a byte-identical copy of
`renderloom/include/synapse/render_pressure_v1.hpp` in the Loam workspace.
Aftermarket Health Stats reads the same OBS frame-budget percentage as
Soma admission. Missing timing stays unavailable; no resource control or
mandatory Renderloom module dependency is added. Edit the canonical
header first and qualify the consumer before refreshing this copy.

\`cue_recipe_v1.hpp\` is the byte-identical standalone snapshot of
renderloom/include/synapse/cue_recipe_v1.hpp. Optional GUI-thread-only
typed cue handoff with Soma. Aftermarket owns cue persistence and sequencing;
Soma retains exact action validation and readback. No Renderloom runtime
dependency, global procedure registration or retained cross-plugin pointer.
