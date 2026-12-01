#!/usr/bin/env python3
"""Vendor one explicitly selected committed Unscene inspector revision."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("unscene", type=Path, help="Local Unscene checkout")
    parser.add_argument("revision", help="Commit or ref to vendor")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    dest = root / "src/shared-inspector"
    commit = subprocess.check_output(
        ["git", "-C", str(args.unscene), "rev-parse", "--verify", args.revision + "^{commit}"],
        text=True,
    ).strip()
    data = subprocess.check_output(
        ["git", "-C", str(args.unscene), "show", commit + ":src/shared-inspector/transform-editor.hpp"]
    )
    dest.mkdir(parents=True, exist_ok=True)
    (dest / "transform-editor.hpp").write_bytes(data)
    (dest / "origin.json").write_text(json.dumps({
        "repository": "https://github.com/myrqyry/unscene",
        "commit": commit,
        "path": "src/shared-inspector/transform-editor.hpp",
        "sha256": hashlib.sha256(data).hexdigest(),
    }, indent=2) + "\n")
    print("Vendored", commit)

if __name__ == "__main__":
    main()
