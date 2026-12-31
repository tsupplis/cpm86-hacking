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
        # Check the result against the configured adapter, independently
        # of the guest's choice of modes. A missed probe cannot skip a test.
        # Mode 0Fh exists on the BIOS systems only, 11h wherever VGA does.
        bios = 0 if concurrent else 1
        for adapter, caps, modes in [('cga', 0, 2), ('ega', 3, 5 + bios),
                                     ('vga', 7, 8 + bios), ('hgc', 0, 1)]:
            with tempfile.TemporaryDirectory() as guest:
                folder = Path(guest)
                shutil.copy(build / 'probe.cmd', folder)
                screen = run_probe(root, folder, concurrent, adapter)
                expected = f'PASS native: shapes caps={caps} modes={modes}'
                if expected not in screen or 'FAIL shapes' in screen:
                    raise RuntimeError(adapter, concurrent, screen)
                system = 'Concurrent CP/M-86' if concurrent else 'CP/M-86'
                print(f'{system} {adapter}: {modes} graphics modes passed', flush=True)
