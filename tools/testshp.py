"""Compile the native graphics probe and check the same binary on both OSes."""
from pathlib import Path
import shutil
import subprocess
import tempfile

from segpce import run_probe

root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
    build = Path(tmp)
    for src in ('tools/shpcheck.c', 'gfx.h', 'util.lib'):
        shutil.copy(root / src, build)
    subprocess.run(['aztec43_acc', '-target=cpm86', '-I.', '-o', 'probe.cmd',
                    'shpcheck.c', 'util.lib'], check=True, cwd=build, timeout=60)
    for concurrent in (False, True):
        with tempfile.TemporaryDirectory() as guest:
            folder = Path(guest)
            shutil.copy(build / 'probe.cmd', folder)
            screen = run_probe(root, folder, concurrent)
            if 'PASS native: shapes' not in screen or 'FAIL shapes' in screen:
                raise RuntimeError(screen)
            print(('Concurrent CP/M-86' if concurrent else 'CP/M-86') +
                  ': four graphics modes passed', flush=True)
