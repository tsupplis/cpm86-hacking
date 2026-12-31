#!/usr/bin/env python3
"""Build the native check of gfx_run_plot and execute it in emu2."""
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent.parent

with tempfile.TemporaryDirectory() as tmp:
    for source in ("tools/runcheck.c", "gfxrun.asm", "gfx.h", "gfxpriv.h"):
        shutil.copy(ROOT / source, tmp)
    subprocess.run(["aztec43_acc", "-target=cpm86", "-I.", "-o", "runcheck.cmd",
                    "runcheck.c", "gfxrun.asm"], cwd=tmp, check=True,
                   capture_output=True, timeout=60)
    result = subprocess.run(["emu2", "-c", "8086", "runcheck.cmd"], cwd=tmp,
                            capture_output=True, timeout=120)
    output = result.stdout.decode(errors="replace")
    assert "PASS run: 4608 lines in 4 page layouts" in output, (output, result.stderr)
    print(output.strip())
