# Aftermarket enhancement backlog — 2026-12-11

Source: supplied “Project Baseline and Constraint Map” (Pasted text 20261212-015205.txt), Phase 3 ranked shortlist. Source ends during E-51 specification; E-22 and E-12 have catalog descriptions but no supplied deep spec. Remaining 90 catalog candidates are exploratory, not accepted implementation commitments. Reconciled against local checkout a7db10e and subsequent E-51 work. Ranking is from the supplied audit, not a measured benchmark.

| Rank | ID | Scope | Current disposition |
| --- | --- | --- | --- |
| 1 | E-21 | Incremental filter graph node synchronization | Partial MVP implemented: same-schema checkbox, numeric, list and single-line text updates retain controls, node proxies and wires, including undo/redo. Non-auxiliary dynamic schema or modal-value changes replace the affected form and reflow geometry while retaining filter card proxies and headers. Same-source topology changes (add/remove/reorder) retain unchanged non-auxiliary cards by UUID; changed metadata/expansion and auxiliary cards are recreated. Auxiliary binding/revision/eligibility changes now invalidate only affected cards; retained neighboring nodes and native rendering/audio behavior are qualified. Still pending: in-place modal button values, finer auxiliary-card/form reuse, geometry item reuse, and measured performance qualification. |
| 2 | E-01 | Native Cue Deck scene, mute and mixer group steps | Pending. Existing four step types; reuse action provider and validate collection/UUID on preflight and dispatch. No arbitrary automation or dummy hotkeys. |
| 3 | E-53 | AudioBus native undo/redo | Pending. ObsRouting mutations lack native history. Guard replay against changed source/collection and external edits; independently qualify device sends. |
| 4 | E-02 | Health popup triage | Pending. Popup still disabled text rows. Open relevant diagnostics; microphone unmute requires explicit action and revalidate exact source identity, never automatic. |
| 5 | E-52 | Full dock layout fidelity | Pending. Current snapshot is native state + required docks. Design reversible capture/restore of locks, collapse, preview docking, legacy compatibility and rollback. |
| 6 | E-23 | Event-driven mixer and patchbay reconciliation | Pending. Timers still drive refresh; measure scans, use generation-based invalidation with bounded fallback and no GUI work from libobs callback threads. |
| 7 | E-31 | UUID-based native mixer identity | Pending. Root mapping still name-based with ambiguity refusal. Do not guess ambiguous identity from layout order; require native evidence or preserve refusal. |
| 8 | E-51 | Expanded checkpoint config inventory | Implemented. Version 2 covers 15 named stores, version 1 preserved; strict collection-specific MIDI identity. No automatic live restore. |
| 9 | E-22 | Rules cache with filesystem invalidation | Pending. Rules::refresh opens and reads on each call before byte comparison. Preserve last-good state, atomic replacement handling, external edits, mutation concurrency. |
| 10 | E-12 | Persist property group collapse across reload | Pending. State currently attached to live QGroupBox; distinguish dialog/source identity, maintain emergency teardown and native property visibility. |

Implementation order may differ from ranking: start with a contained recovery improvement, then choose individually verifiable slices. E-51 is explicitly capture/read/export only. E-54 live restore is a separate, unapproved safety-sensitive design. No private config contents stored in this backlog.
