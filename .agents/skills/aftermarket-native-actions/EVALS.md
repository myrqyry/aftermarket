# Behavioral evaluation cases (designed; not executed)

Compare baseline and guided agents on the actual repository; record route, actions, output and runtime evidence.

## 1. Filter moved

Reject stale parent/filter identity rather than selecting by name.

## 2. Provider absent

Normal command-center navigation still works.

## 3. Explicit invocation

Opening inspector must not invoke discovered actions.

Non-trigger: an unrelated typo or explicit build-only task should not load this specialist.
