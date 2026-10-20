#!/usr/bin/env python3
"""Copy the highest numeric Creo part/assembly revision to a stable name."""

import argparse
import filecmp
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile


CAD_VERSION = re.compile(r"(.+\.(?:prt|asm))\.([0-9]+)\Z", re.IGNORECASE)
REPO_ROOT = Path(__file__).resolve().parent.parent


def git(root, *args):
    result = subprocess.run(
        ["git", "-C", str(root), *args], capture_output=True, check=True
    )
    return result.stdout


def archived_sources(root):
    """Unchanged committed revisions beside a committed stable part are archives.

    They must not undo a reviewed stable part after a pull. Locally modified
    revisions and new, untracked revisions remain eligible sources.
    """
    if not (root / ".git").exists():
        return set()
    head = subprocess.run(
        ["git", "-C", str(root), "rev-parse", "--verify", "--quiet", "HEAD"],
        capture_output=True
    )
    if head.returncode == 1:  # Newly initialized repository without a commit.
        return set()
    head.check_returncode()
    committed = {
        os.fsdecode(path) for path in git(root, "ls-tree", "-r", "--name-only", "-z", "HEAD").split(b"\0")
        if path
    }
    changed = {
        os.fsdecode(path) for path in git(root, "diff", "--no-renames", "--name-only", "-z", "HEAD", "--").split(b"\0")
        if path
    }
    archived = set()
    for name in committed - changed:
        source = root / name
        match = CAD_VERSION.fullmatch(source.name)
        if match and source.with_name(match[1]).relative_to(root).as_posix() in committed:
            archived.add(source)
    return archived


def latest_parts(root, archived=()):
    """Group by directory and basename; do not follow symlinks or enter .git."""
    latest = {}

    def walk_error(error):
        raise error

    for directory, directories, files in os.walk(root, onerror=walk_error):
        directories[:] = sorted(
            name for name in directories
            if name != ".git" and not (Path(directory) / name).is_symlink()
        )
        for name in sorted(files):
            match = CAD_VERSION.fullmatch(name)
            if not match:
                continue
            source = Path(directory) / name
            if source in archived:
                continue
            if source.is_symlink() or not source.is_file():
                raise ValueError(f"Keine regulaere CAD-Quelldatei: {source}")
            target = source.with_name(match[1])
            version = int(match[2])
            previous = latest.get(target)
            if previous is not None and version == previous[0]:
                raise ValueError(f"Mehrdeutige Versionsnummer: {previous[1]} / {source}")
            if previous is None or version > previous[0]:
                latest[target] = (version, source)
    return [(source, target) for target, (_, source) in sorted(latest.items())]


def copy_if_changed(source, target):
    if target.is_symlink():
        raise ValueError(f"CAD-Ziel darf kein Symlink sein: {target}")
    if target.exists() and filecmp.cmp(source, target, shallow=False):
        return False
    # Replace atomically so a failed copy does not truncate an existing target.
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(dir=target.parent, delete=False) as output:
            temporary = Path(output.name)
            with source.open("rb") as incoming:
                shutil.copyfileobj(incoming, output)
        shutil.copymode(source, temporary)
        os.replace(temporary, target)
    finally:
        if temporary is not None and temporary.exists():
            temporary.unlink()
    return True


def prepare(root, stage=False):
    root = root.resolve()
    if not root.is_dir():
        raise ValueError(f"Verzeichnis fehlt: {root}")
    if stage:
        git(root, "rev-parse", "--show-toplevel")
    parts = latest_parts(root, archived_sources(root))
    if not parts:
        print("Keine neuen/geaenderten Creo-Quellen gefunden; nichts zu tun.")
    staged = []
    for source, target in parts:
        if copy_if_changed(source, target):
            print(f"Aktualisiert: {source.relative_to(root)} -> {target.relative_to(root)}")
        if stage:
            # Compare with the index as well: retries after a failed commit must
            # still stage a previously generated, otherwise unchanged target.
            relative = target.relative_to(root).as_posix()
            literal = f":(literal){relative}"
            tracked = bool(git(root, "ls-files", "-z", "--", literal))
            changed = git(root, "diff", "--name-only", "-z", "--", literal)
            if not tracked or changed:
                staged.append(literal)
    if staged:
        git(root, "add", "--", *staged)
        print(f"CAD-Ziele gestagt: {len(staged)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stage", action="store_true", help="Nur vorbereitete CAD-Ziele stagen")
    parser.add_argument("--root", type=Path, default=REPO_ROOT, help="Repository-Verzeichnis")
    args = parser.parse_args()
    try:
        prepare(args.root, args.stage)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"CAD-Vorbereitung fehlgeschlagen: {error}", file=sys.stderr)
        if isinstance(error, subprocess.CalledProcessError) and error.stderr:
            print(error.stderr.decode(errors="replace"), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
