"""Run the segment probe on a disposable CP/M-86 boot and data disk."""
import os
import pty
import re
import select
import shutil
import subprocess
import sys
import time


def run_probe(root, folder):
    def run(*args):
        subprocess.run(args, cwd=root, check=True, timeout=30)

    (folder / 'ref').mkdir()
    shutil.copyfile(root / 'ref/cpm86-1.1.img', folder / 'ref/cpm86-1.1.img')
    shutil.copytree(root / 'rom', folder / 'rom')
    config = (root / 'cpm86.cfg').read_text().replace('sdl:lowpass=5000', 'null')
    (folder / 'pce.cfg').write_text(config)
    logical = folder / 'logical.img'
    run(sys.executable, 'tools/pack_floppy_320.py', logical, '--format', 'cpm86-320',
        '--boot', 'ref/bootsect.bin', '--loader', 'ref/loader.bin')
    run('cpmcp', '-f', 'cpm86-320', logical, folder / 'probe.cmd', '0:')
    run(sys.executable, 'tools/pack_floppy_order.py', 'twist', logical, folder / 'cpmtest.img')

    master, slave = pty.openpty()
    try:
        with subprocess.Popen([os.environ.get('PCE', 'pce-ibmpc'), '-c', 'pce.cfg',
                               '-t', 'null', '-g', 'vga'], cwd=folder,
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
                    for _ in range(100):
                        monitor('c 100000')
                        monitor('save screen.bin bin b800:0 fa0')
                        chars = (folder / 'screen.bin').read_bytes()[::2].decode('cp437')
                        screen = '\n'.join(chars[i:i+80].rstrip() for i in range(0, 2000, 80))
                        if re.search(pattern, screen, re.M):
                            return screen
                    raise RuntimeError('PCE screen timeout:\n' + screen)

                monitor()
                until(r'^A>$')
                for key in ['b', '+shift semicolon -shift', *'probe', 'return']:
                    monitor('key ' + key)
                    monitor('c 10000')
                return until(r'^(PASS native:|FAIL cmdseg).*\n(?:.*\n)*A>$')
            finally:
                machine.kill()
    finally:
        os.close(slave)
        os.close(master)
