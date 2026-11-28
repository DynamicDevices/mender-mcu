#!/usr/bin/env python3
"""Portable actual namespace I/O tests; no hardware/mount/erase. Assisted-by: Briar."""
from pathlib import Path
import subprocess
import tempfile
root=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix='f1-records-') as temporary:
    binary=Path(temporary)/'test'
    subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-pedantic',
        '-fsanitize=address,undefined','-fno-omit-frame-pointer','-I'+str(root/'include'),
        str(root/'tests/f1-records/test.c'),'-o',str(binary)],check=True,timeout=30)
    subprocess.run([str(binary)],check=True,timeout=30)
