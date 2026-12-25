# SPDX-License-Identifier: GPL-2.0-or-later
"""Compile and run the write-only SRST_MISC CLR core diagnostics without starting QEMU."""
import os
from pathlib import Path
import shutil
import subprocess

import pytest

HERE = Path(__file__).resolve().parent
CFLAGS = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined"]


def test_srst_misc_clr_core_host_selftest(tmp_path):
    tmpdir = os.environ.get("TMPDIR")
    assert tmpdir, "set TMPDIR to a project-owned directory"
    base = Path(tmpdir).resolve()
    assert tmp_path.resolve().is_relative_to(base), "tmp_path must follow TMPDIR"
    if shutil.which("cc") is None:
        pytest.skip("cc not available")
    exe = tmp_path / "test-srst-misc-clr"
    built = subprocess.run(
        ["cc", *CFLAGS, "-I", str(HERE), "-o", str(exe),
         str(HERE / "srst-misc-clr.c"), str(HERE / "test-srst-misc-clr.c")],
        capture_output=True, text=True, timeout=120)
    assert built.returncode == 0, built.stdout + built.stderr
    ran = subprocess.run([str(exe)], capture_output=True, text=True, timeout=120)
    assert ran.returncode == 0, ran.stdout + ran.stderr
    assert "ALL" in ran.stdout and "CHECKS PASSED" in ran.stdout, ran.stdout
