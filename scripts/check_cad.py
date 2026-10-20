#!/usr/bin/env python3
"""Reject added/changed numbered Creo files, allowing unchanged tracked legacy files."""

import argparse
from pathlib import PurePosixPath
import subprocess
import sys

from prepare_cad import CAD_VERSION, REPO_ROOT, git


def check(root, base):
    # --no-renames treats renames/copies to a numbered name as additions, too.
    changed = git(
        root, "diff", "--no-renames", "--name-only", "-z",
        "--diff-filter=ACMT", base, "HEAD", "--"
    )
    invalid = [
        path.decode("utf-8", errors="replace")
        for path in changed.split(b"\0") if path
        if CAD_VERSION.fullmatch(PurePosixPath(path.decode("utf-8", errors="replace")).name)
    ]
    if invalid:
        print("Nummerierte Creo-Dateien im PR geaendert. Bitte feste .prt/.asm-Namen verwenden:", file=sys.stderr)
        for path in invalid:
            print(f"  {path}", file=sys.stderr)
        return 1
    print("CAD-PR-Pruefung bestanden (unveraenderte Altbestaende sind erlaubt).")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", required=True, help="Commit-SHA des PR-Basisstands")
    args = parser.parse_args()
    try:
        # Resolve first; subsequent diff arguments always receive a commit SHA.
        base = git(REPO_ROOT, "rev-parse", "--verify", "--end-of-options", args.base + "^{commit}")
        return check(REPO_ROOT, base.decode().strip())
    except (OSError, subprocess.CalledProcessError) as error:
        print(f"CAD-PR-Pruefung fehlgeschlagen: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
