# SPDX-License-Identifier: GPL-2.0-or-later
import os
from pathlib import Path
import subprocess


def test_f55a_word_host(tmp_path):
    assert tmp_path.resolve().is_relative_to(Path(os.environ['TMPDIR']).resolve())
    exe = tmp_path / 'test-f55a-word'
    subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', '-fsanitize=address,undefined',
                    str(Path(__file__).with_name('test-f55a-word.c')), '-o', str(exe)],
                   check=True, timeout=120)
    subprocess.run([str(exe)], check=True, timeout=120)
