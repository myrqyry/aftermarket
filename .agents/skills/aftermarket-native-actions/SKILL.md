---
name: aftermarket-native-actions
description: Use for Aftermarket command-center discovery, invocation, target resolution or confirmation of optional native source and attached-filter actions. Not for arbitrary property writes, Timeline scheduling or provider implementation.
---

# Aftermarket native actions

1. Inspect src/source-actions.cpp, src/source-actions.h, src/command-center.cpp and src/plugin.cpp. Reuse mqr_source_actions_v1 and mqr_source_action_v1 rather than introducing another mandatory cross-plugin transport. Only present supported bounded action descriptors.
2. Resolve exact current public source or public parent plus attached filter UUID/type; validate attachment and re-read the manifest before dispatch. Ignore removed/private/stale targets. Preserve explicit user action and existing confirmation/invalidation state; opening search or inspecting a schema cannot invoke actions.
3. Respect UI-thread dispatch and scene collection generations. An action accepted by a provider is admission only; it may still be queued, unavailable or fail during its own execution. Do not invent completion acknowledgement.
4. Cover malformed/oversized manifests, missing providers, detach/rename/removal, selection invalidation and real provider action. Run tests/source-actions-test.cpp via CTest plus tests/native/run-source-actions.sh in the disposable OBS environment. Inspect real action effects and clean shutdown; never require a provider for normal command-center use.

Done: the exact live advertised action is invoked only through the intended interaction; unsupported providers and stale identities degrade safely.

For provenance and designed behavioral cases see SOURCES.md and EVALS.md.
