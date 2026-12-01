# Shared native inspector

The GPL-3.0-or-later transform editor is vendored from Unscene at the revision
recorded in origin.json. No network download or runtime dependency is needed.
Do not independently modify this mirror. Update the canonical Unscene
component, verify its tests, commit, then run:

    python3 scripts/sync-shared-inspector.py /path/to/unscene <commit>

Rebuild Aftermarket, run CTest and tests/native/run-inspector-edits.sh.
Hosts retain separate preset persistence and item identity/history rules.
