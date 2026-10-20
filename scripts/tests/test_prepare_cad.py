"""CAD and real Git-hook tests; every fixture lives in a temporary directory."""

import contextlib
import io
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import prepare_cad
import check_cad


PROJECT = Path(__file__).resolve().parents[2]


class CadTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="cad test ")
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.env = {key: value for key, value in os.environ.items() if not key.startswith("GIT_")}
        self.env.update(GIT_CONFIG_NOSYSTEM="1", GIT_CONFIG_GLOBAL=os.devnull)

    def write(self, name, content=b"part"):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(content)
        return path

    def git(self, *args, ok=True):
        result = subprocess.run(
            ["git", "-C", str(self.root), *args], env=self.env,
            capture_output=True, text=True
        )
        if ok:
            self.assertEqual(result.returncode, 0, result.stderr)
        return result

    def init_git(self):
        self.git("init", "-q")
        self.git("config", "user.name", "CAD Test")
        self.git("config", "user.email", "cad-test@example.invalid")
        self.git("config", "commit.gpgsign", "false")
        self.git("config", "core.autocrlf", "false")
        self.git("config", "core.hooksPath", ".githooks")
        self.write("initial.txt")
        self.git("add", "initial.txt")
        self.git("commit", "-qm", "Initial")

    def install_hook(self):
        for name in ("scripts/prepare_cad.py", ".githooks/pre-commit"):
            target = self.root / name
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(PROJECT / name, target)
        (self.root / ".githooks/pre-commit").chmod(0o755)

    def prepare(self, stage=False):
        with contextlib.redirect_stdout(io.StringIO()):
            prepare_cad.prepare(self.root, stage)

    def test_numeric_10_wins_over_9_and_originals_survive(self):
        self.write("Hardware/gitter.prt.9", b"old")
        self.write("Hardware/gitter.prt.10", b"new")
        self.prepare()
        self.assertEqual((self.root / "Hardware/gitter.prt").read_bytes(), b"new")
        self.assertEqual((self.root / "Hardware/gitter.prt.9").read_bytes(), b"old")
        self.assertEqual((self.root / "Hardware/gitter.prt.10").read_bytes(), b"new")

    def test_assembly_numeric_selection_and_staging(self):
        self.init_git()
        self.write("CAD/pixelboard.asm.9", b"old")
        self.write("CAD/pixelboard.asm.10", b"new")
        self.write("CAD/other.ASM.2", b"uppercase")
        self.prepare(stage=True)
        self.assertEqual((self.root / "CAD/pixelboard.asm").read_bytes(), b"new")
        self.assertEqual((self.root / "CAD/other.ASM").read_bytes(), b"uppercase")
        self.assertEqual((self.root / "CAD/pixelboard.asm.9").read_bytes(), b"old")
        names = set(self.git("diff", "--cached", "--name-only").stdout.splitlines())
        self.assertEqual(names, {"CAD/pixelboard.asm", "CAD/other.ASM"})

    def test_assembly_hook_stages_only_stable_name(self):
        self.init_git()
        self.install_hook()
        self.write("pixelboard.asm.5", b"assembly")
        self.git("commit", "--allow-empty", "-qm", "Assembly")
        names = self.git("diff-tree", "--no-commit-id", "--name-only", "-r", "HEAD").stdout.splitlines()
        self.assertEqual(names, ["pixelboard.asm"])

    def test_archived_assembly_does_not_revert_stable_name(self):
        self.init_git()
        self.write("pixelboard.asm.5", b"archive")
        self.write("pixelboard.asm", b"reviewed")
        self.git("add", "pixelboard.asm", "pixelboard.asm.5")
        self.git("commit", "-qm", "Archive")
        self.prepare(stage=True)
        self.assertEqual((self.root / "pixelboard.asm").read_bytes(), b"reviewed")
        self.assertEqual(self.git("diff", "--cached", "--name-only").stdout, "")

    def test_pr_check_allows_stable_assembly_and_rejects_numbered_assembly(self):
        self.init_git()
        base = self.git("rev-parse", "HEAD").stdout.strip()
        self.write("pixelboard.asm")
        self.git("add", "pixelboard.asm")
        self.git("commit", "-qm", "Stable assembly")
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(check_cad.check(self.root, base), 0)
        self.write("pixelboard.asm.5")
        self.git("add", "pixelboard.asm.5")
        self.git("commit", "-qm", "Numbered assembly")
        output = io.StringIO()
        with contextlib.redirect_stderr(output):
            self.assertEqual(check_cad.check(self.root, base), 1)
        self.assertIn("pixelboard.asm.5", output.getvalue())

    def test_independent_directories_names_and_uppercase(self):
        for name in ("a/gitter.prt.10", "b/gitter.prt.9", "a/ecke.PRT.2"):
            self.write(name, name.encode())
        self.write("a/gitter.prt.20.bak")
        self.prepare()
        for name in ("a/gitter.prt.10", "b/gitter.prt.9", "a/ecke.PRT.2"):
            self.assertEqual((self.root / name.rsplit(".", 1)[0]).read_bytes(), name.encode())

    def test_missing_sources_are_noop_and_existing_target_is_preserved(self):
        target = self.write("gitter.prt", b"existing")
        self.prepare()
        self.assertEqual(target.read_bytes(), b"existing")
        self.assertEqual(list(self.root.iterdir()), [target])

    def test_missing_root_fails(self):
        with self.assertRaises(ValueError):
            prepare_cad.prepare(self.root / "missing")

    def test_unchanged_target_keeps_timestamp(self):
        self.write("gitter.prt.10", b"same")
        target = self.write("gitter.prt", b"same")
        os.utime(target, ns=(1_000_000_000, 1_000_000_000))
        before = target.stat().st_mtime_ns
        self.prepare()
        self.assertEqual(target.stat().st_mtime_ns, before)

    def test_same_size_changed_content_is_copied(self):
        self.write("gitter.prt.10", b"new")
        target = self.write("gitter.prt", b"old")
        self.prepare()
        self.assertEqual(target.read_bytes(), b"new")

    def test_disappeared_source_fails_without_truncating_target(self):
        target = self.write("gitter.prt", b"existing")
        with self.assertRaises(FileNotFoundError):
            prepare_cad.copy_if_changed(self.root / "missing.prt.10", target)
        self.assertEqual(target.read_bytes(), b"existing")
        self.assertEqual(list(self.root.iterdir()), [target])

    def test_copy_failure_preserves_target_and_cleans_temporary_file(self):
        source = self.write("gitter.prt.10", b"new")
        target = self.write("gitter.prt", b"old")
        with patch.object(prepare_cad.shutil, "copyfileobj", side_effect=OSError("disk full")):
            with self.assertRaises(OSError):
                prepare_cad.copy_if_changed(source, target)
        self.assertEqual(target.read_bytes(), b"old")
        self.assertEqual(len(list(self.root.iterdir())), 2)

    def test_default_does_not_stage(self):
        self.init_git()
        self.write("gitter.prt.10")
        self.prepare()
        self.assertEqual(self.git("diff", "--cached", "--name-only").stdout, "")

    def test_stage_only_targets_and_retry_after_unstaged_preparation(self):
        self.init_git()
        self.write("CAD with spaces/gitter.prt.10", b"new")
        self.write("unrelated.txt")
        self.write("already-staged.txt")
        self.git("add", "already-staged.txt")
        self.prepare()  # A separate manual preparation must not prevent --stage.
        self.prepare(stage=True)
        names = set(self.git("diff", "--cached", "--name-only").stdout.splitlines())
        self.assertEqual(names, {"CAD with spaces/gitter.prt", "already-staged.txt"})
        before = (self.root / ".git/index").stat().st_mtime_ns
        self.prepare(stage=True)
        self.assertEqual((self.root / ".git/index").stat().st_mtime_ns, before)

    def test_stage_failure_returns_nonzero(self):
        self.init_git()
        self.write(".gitignore", b"*.prt\n")
        self.write("gitter.prt.10")
        result = subprocess.run(
            [sys.executable, str(PROJECT / "scripts/prepare_cad.py"), "--root", str(self.root), "--stage"],
            env=self.env, capture_output=True, text=True
        )
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("fehlgeschlagen", result.stderr)
        self.assertEqual(self.git("diff", "--cached", "--name-only").stdout, "")

    def test_real_hook_commits_only_cad_target(self):
        self.init_git()
        self.install_hook()
        self.write("gitter.prt.9", b"old")
        self.write("gitter.prt.10", b"new")
        self.write("unrelated.txt")
        # Git checks for an empty index before applying hook additions. This
        # explicit flag lets a CAD-only hook supply the entire commit content.
        self.git("commit", "--allow-empty", "-qm", "CAD")
        names = self.git("diff-tree", "--no-commit-id", "--name-only", "-r", "HEAD").stdout.splitlines()
        self.assertEqual(names, ["gitter.prt"])
        self.assertEqual(self.git("show", "HEAD:gitter.prt").stdout, "new")

    def test_real_hook_preparation_error_aborts_commit(self):
        self.init_git()
        self.install_hook()
        self.write("gitter.prt.10")
        (self.root / "gitter.prt").mkdir()  # Invalid output must fail closed.
        self.write("intentional.txt")
        self.git("add", "intentional.txt")
        before = self.git("rev-parse", "HEAD").stdout
        result = self.git("commit", "-qm", "Must fail", ok=False)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("fehlgeschlagen", result.stderr)
        self.assertEqual(self.git("rev-parse", "HEAD").stdout, before)
        self.assertEqual(self.git("diff", "--cached", "--name-only").stdout.strip(), "intentional.txt")

    def test_normal_commit_adds_cad_without_staging_unrelated_files(self):
        self.init_git()
        self.install_hook()
        self.write("gitter.prt.10", b"new")
        self.write("intentional.txt")
        self.write("unrelated.txt")
        self.git("add", "intentional.txt")
        self.git("commit", "-qm", "Normal commit")
        names = set(self.git("diff-tree", "--no-commit-id", "--name-only", "-r", "HEAD").stdout.splitlines())
        self.assertEqual(names, {"intentional.txt", "gitter.prt"})

    def test_real_hook_git_add_error_aborts_commit(self):
        self.init_git()
        self.install_hook()
        self.write(".gitignore", b"*.prt\n")
        self.write("gitter.prt.10")
        self.write("intentional.txt")
        self.git("add", "intentional.txt")
        before = self.git("rev-parse", "HEAD").stdout
        result = self.git("commit", "-qm", "Must fail", ok=False)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("fehlgeschlagen", result.stderr)
        self.assertEqual(self.git("rev-parse", "HEAD").stdout, before)

    def test_symlink_target_is_not_followed(self):
        if os.name == "nt":
            self.skipTest("Windows symlink creation requires additional privileges")
        self.write("gitter.prt.10", b"new")
        other = self.write("other", b"preserved")
        (self.root / "gitter.prt").symlink_to(other)
        with self.assertRaises(ValueError):
            self.prepare()
        self.assertEqual(other.read_bytes(), b"preserved")

    def test_failed_commit_can_be_retried_without_touching_cad(self):
        self.init_git()
        self.install_hook()
        hook = self.write(".githooks/commit-msg", b"#!/bin/sh\nexit 1\n")
        hook.chmod(0o755)
        self.write("gitter.prt.10", b"new")
        before = self.git("rev-parse", "HEAD").stdout
        self.assertNotEqual(self.git("commit", "--allow-empty", "-qm", "Fail", ok=False).returncode, 0)
        self.assertEqual(self.git("rev-parse", "HEAD").stdout, before)
        hook.unlink()
        self.git("reset", "-q")  # Retry even if user unstaged the generated target.
        self.git("commit", "--allow-empty", "-qm", "Retry")
        self.assertEqual(self.git("show", "HEAD:gitter.prt").stdout, "new")

    def test_gitignore_does_not_untrack_legacy_parts(self):
        self.init_git()
        self.write("old.prt.1")
        self.git("add", "old.prt.1")
        self.git("commit", "-qm", "Legacy")
        shutil.copyfile(PROJECT / ".gitignore", self.root / ".gitignore")
        self.write("new.prt.10")
        self.assertIn("old.prt.1", self.git("ls-files").stdout)
        self.assertEqual(self.git("check-ignore", "new.prt.10").stdout.strip(), "new.prt.10")
        self.write("new.asm.10")
        self.assertEqual(self.git("check-ignore", "new.asm.10").stdout.strip(), "new.asm.10")

    def seed_archived_part(self):
        self.init_git()
        self.write("gitter.prt.18", b"archived")
        self.write("gitter.prt", b"reviewed")
        self.git("add", "gitter.prt.18", "gitter.prt")
        self.git("commit", "-qm", "Reviewed part with legacy source")

    def test_archived_revision_does_not_revert_reviewed_target(self):
        self.seed_archived_part()
        target = self.root / "gitter.prt"
        before = target.stat().st_mtime_ns
        self.prepare(stage=True)
        self.assertEqual(target.read_bytes(), b"reviewed")
        self.assertEqual(target.stat().st_mtime_ns, before)
        self.assertEqual(self.git("diff", "--cached", "--name-only").stdout, "")
        self.assertEqual((self.root / "gitter.prt.18").read_bytes(), b"archived")

    def test_lower_new_local_revision_wins_over_unchanged_archive(self):
        self.seed_archived_part()
        self.write("gitter.prt.1", b"local edit after opening stable part")
        self.prepare(stage=True)
        self.assertEqual((self.root / "gitter.prt").read_bytes(), b"local edit after opening stable part")
        self.assertEqual(self.git("diff", "--cached", "--name-only").stdout.strip(), "gitter.prt")

    def test_modified_tracked_revision_remains_eligible(self):
        self.seed_archived_part()
        self.write("gitter.prt.18", b"edited legacy source")
        self.prepare(stage=True)
        self.assertEqual((self.root / "gitter.prt").read_bytes(), b"edited legacy source")
        self.assertEqual(self.git("diff", "--cached", "--name-only").stdout.strip(), "gitter.prt")

    def test_staged_revision_is_not_treated_as_unchanged_archive(self):
        self.seed_archived_part()
        self.write("gitter.prt.18", b"staged edit")
        self.git("add", "gitter.prt.18")
        self.prepare(stage=True)
        self.assertEqual((self.root / "gitter.prt").read_bytes(), b"staged edit")

    def test_hook_preserves_reviewed_part_on_unrelated_commit(self):
        self.seed_archived_part()
        self.install_hook()
        self.write("intentional.txt")
        self.git("add", "intentional.txt")
        self.git("commit", "-qm", "Software-only commit")
        self.assertEqual(self.git("show", "HEAD:gitter.prt").stdout, "reviewed")
        names = self.git("diff-tree", "--no-commit-id", "--name-only", "-r", "HEAD").stdout.splitlines()
        self.assertEqual(names, ["intentional.txt"])

    def test_pr_check_allows_unchanged_legacy_but_rejects_new_and_modified_revisions(self):
        self.init_git()
        self.write("old.prt.1")
        self.git("add", "old.prt.1")
        self.git("commit", "-qm", "Legacy")
        base = self.git("rev-parse", "HEAD").stdout.strip()
        self.write("gitter.prt")
        self.git("add", "gitter.prt")
        self.git("commit", "-qm", "Stable")
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(check_cad.check(self.root, base), 0)
        self.write("old.prt.1", b"changed")
        self.write("new.prt.10")
        self.git("add", "old.prt.1", "new.prt.10")
        self.git("commit", "-qm", "Bad revisions")
        output = io.StringIO()
        with contextlib.redirect_stderr(output):
            self.assertEqual(check_cad.check(self.root, base), 1)
        self.assertIn("old.prt.1", output.getvalue())
        self.assertIn("new.prt.10", output.getvalue())


if __name__ == "__main__":
    unittest.main()
