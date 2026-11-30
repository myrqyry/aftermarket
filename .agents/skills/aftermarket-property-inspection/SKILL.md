---
name: aftermarket-property-inspection
description: Use for Aftermarket command-center native property introspection, dynamic property metadata, source/filter schema inspection and stale queued inspection. Not for writing arbitrary settings, generic theme work, or external source actions.
---

# Aftermarket native property inspection

1. Begin with src/quick-find-obs.cpp, src/quick-find.h, src/command-center.cpp and src/plugin.cpp. Preserve the @ search, selected result and explicit Shift+Enter / Inspect property keys interaction; inspection is read-only. Use docs/user-guide.md for the visible contract.
2. Resolve the exact public owner UUID, source UUID/type and attached filter identity. Reject removed/private owners, detached filters and stale source types. Acquire OBS properties/settings with RAII; bound schema traversal (currently 512 entries, depth 12) and strings. Recursively display group paths and declared property types.
3. Expose only allowed scalar bool/int/float values; omit text (including passwords), paths, lists, colors and compound data. Do not dump obs_data JSON or log hidden settings. Conditional visibility/ranges are possible future additions, not a feature of the current inspector; use the actual property's metadata and explicit semantics, not assumptions.
4. Keep Qt interactions on the owning thread. Collection invalidation must cancel queued work, close stale inspectors and clear prior catalogs/confirmation. Do not dispatch stale entry references after scene collection changes.
5. Extend tests/quick-find-obs-test.cpp and tests/command-center-test.cpp with real source/filter schema, protected data, nested groups, stale owners, keyboard and button routes. Run ctest --test-dir build --output-on-failure and tests/native/run-command-center.sh against the intended built module. In native probes poll for observed state with bounded timeout rather than fixed delays that race queued dispatch and cleanup.

Done: actual declared schema is displayed for the intended live target without mutation or data exposure, and native collection-switch/teardown behavior is checked. No inference of write or action capability from property visibility.

For provenance and designed behavioral cases see SOURCES.md and EVALS.md.
