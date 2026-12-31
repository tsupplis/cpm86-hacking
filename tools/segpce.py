"""Run the segment probe on a disposable CP/M-86 boot and data disk."""
import os
import pty
import re
import select
import shutil
import subprocess
import sys
import time


def run_probe(root, folder, concurrent=False, adapter='vga'):
    def run(*args):
        subprocess.run(args, cwd=root, check=True, timeout=30)

    (folder / 'ref').mkdir()
    boot = 'ref/ccpm86-3.1.img' if concurrent else 'ref/cpm86-1.1.img'
    shutil.copyfile(root / boot, folder / boot)
    shutil.copytree(root / 'rom', folder / 'rom')
    config = (root / ('ccpm86.cfg' if concurrent else 'cpm86.cfg')).read_text().replace('sdl:lowpass=5000', 'null')
    # The disposable probe uses A: and B: only. Production starters also
    # require the demos disk on C:, which this isolated fixture never reads.
    config = config.replace('file     = "cpm86-demo.img"\n\toptional = 0',
                            'file     = "cpm86-demo.img"\n\toptional = 1')
    (folder / 'pce.cfg').write_text(config)
    logical = folder / 'logical.img'
    run(sys.executable, 'tools/pack_floppy_320.py', logical, '--format', 'cpm86-320',
        '--boot', 'ref/bootsect.bin', '--loader', 'ref/loader.bin')
    run('cpmcp', '-f', 'cpm86-320', logical, folder / 'probe.cmd', '0:')
    run(sys.executable, 'tools/pack_floppy_order.py', 'twist', logical, folder / 'cpm86-bin.img')

    master, slave = pty.openpty()
    try:
        with subprocess.Popen([os.environ.get('PCE', 'pce-ibmpc'), '-c', 'pce.cfg',
                               '-t', 'null', '-g', adapter], cwd=folder,
                              stdin=slave, stdout=slave, stderr=slave) as machine:
            try:
                def monitor(command=None):
                    if command:
                        os.write(master, (command + '\n').encode())
                    deadline = time.monotonic() + (10 if command else 60)
                    output = bytearray()
                    while time.monotonic() < deadline:
                        if select.select([master], [], [], 0.05)[0]:
                            output.extend(os.read(master, 65536))
                            if output.endswith(b'\n-'):
                                return
                        if machine.poll() is not None:
                            break
                    raise RuntimeError(f'PCE monitor failed at {command}: {output[-1400:]!r}')

                def until(pattern):
                    for _ in range(400):
                        monitor('c 100000')
                        # Monochrome adapters keep their text at B000.
                        segment = 'b000' if adapter in ('mda', 'hgc') else 'b800'
                        monitor(f'save screen.bin bin {segment}:0 fa0')
                        chars = (folder / 'screen.bin').read_bytes()[::2].decode('cp437')
                        screen = '\n'.join(chars[i:i+80].rstrip() for i in range(0, 2000, 80))
                        if re.search(pattern, screen, re.M):
                            return screen
                    raise RuntimeError('PCE screen timeout:\n' + screen)

                monitor()
                prompt = r'^.{0,8}A.{0,3}>$' if concurrent else r'^A>$'
                until(prompt)
                for key in ['b', '+shift semicolon -shift', *'probe', 'return']:
                    monitor('key ' + key)
                    monitor('c 100000')
                return until(r'(?im)^(PASS native:|FAIL ).*[\s\S]*' + prompt)
            finally:
                machine.kill()
    finally:
        os.close(slave)
        os.close(master)
