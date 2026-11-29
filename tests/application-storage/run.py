#!/usr/bin/env python3
"""Actual generic owner API with synthetic faults. Assisted-by: Briar."""
from pathlib import Path
import subprocess
import tempfile
root=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix='application-records-') as tmp:
    binary=Path(tmp)/'test'
    subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-pedantic',
        '-fsanitize=address,undefined','-fno-omit-frame-pointer','-fno-pie','-no-pie',
        '-I'+str(root/'include'),str(root/'tests/application-storage/test.c'),
        '-o',str(binary)],check=True,timeout=30)
    subprocess.run([str(binary)],check=True,timeout=30)
