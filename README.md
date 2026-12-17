# CP/M-86 Hacking

## Synopsis

A couple of experiments for fun with CP/M-86. The focus is on IBM XT CP/M-86 and derivatives on PC. But most of the tools work with the Just4Fun V20-MBC SBC.

![CP/M-86 1.1](images/cpm86.png)

## Where to find CP/M-86?

The source for CP/M-86 doc, sources and binaries is http://www.cpm.z80.de.

A cleaned-up distribution and kernel is available at https://github.com/tsupplis/cpm86-kernel. This distribution is working well in virtual environments, patched with all known patches and AT friendly.

## Tools

### File and Console Tools

| Tool | Purpose | Usage and options |
| --- | --- | --- |
| `ls` | Directory listing | `ls [-h] \| [-a] [-p] [-s\|-r] [-l\|-b] filepat`<br>`filepat` is `[user/]filespec` with wildcards. `-a` includes system/hidden files, `-p` pauses, `-s`/`-r` sort, and `-l`/`-b` select long/basic output. |
| `rm` | File deletion | `rm [-h] \| [-a][-i][-f] filepat`<br>`-a` includes system/hidden files, `-i` asks for confirmation, and `-f` deletes read-only files. |
| `more` | Paginated file display | `more -h \| [infile]`<br>`infile` is a `[user/]filespec`. |
| `copycon` | Copy console input to a file | `copycon -h \| [-a] filename`<br>`filename` is a `[user/]filespec`; `-a` appends. Ctrl-C or Ctrl-Z finishes input. |
| `dump` | Hexadecimal dump | `dump -h \| [-p][-r] [infile]`<br>`-p` pauses each page and `-r` selects raw output. |
| `mode` | Screen configuration | `mode -h \| option option ...`<br>Supports `cls`, `cursor=on/off`, `statln=on/off`, `status=`, `fg=`, and `bg=`. CP/M-86 1.1 for PC/XT only. |
| `touch` | Empty file creation | `touch [-h] \| filespec` |
| `wc` | Count file contents | `wc [-h] \| [-a] filepat [filepat] ...`<br>Counts words, lines, and characters. `-a` includes system/hidden files. |
| `printenv` | Display environment variables | `printenv [-h]`<br>Status text supports `\\s` for space, `\\` for backslash, `\\u` for upper case, and `\\l` for lower case. |

### System and Demo Tools

| Tool | Purpose | Compatibility or build note |
| --- | --- | --- |
| `reboot` | Cold or warm reboot | `reboot [w]`<br>No argument performs a cold reboot; `w` performs a warm reboot (skips the BIOS memory test). Flushes disks first. PC only. |
| `cls` | Clear the screen | `cls` targets VT52; `clsansi` targets VT100/ANSI terminals. |
| `pause` | Wait for a keystroke | CP/M-86 submit tool. |
| `wait` | Wait for n seconds (1-9) | BIOS timer on BDOS `22h`; BDOS delay on later CP/M-family systems, including Concurrent. |
| `jobctl`, `jobexec` | Single-worker command queue | On CCP/M-86 3.1 or Concurrent DOS 4.1, run `JOBCTL START` on a spare virtual console. From another, use `JOBCTL SUBMIT command [args]`. Four commands can wait while one runs. After the last submission, use `JOBCTL STOP` to finish queued work and release the worker console. |
| `bridge` | Two trains share a single-track bridge | On CCP/M-86 3.1 or Concurrent DOS 4.1, run `BRIDGE EAST` and `BRIDGE WEST` on separate virtual consoles. Space enters or leaves the bridge. A red signal clears automatically when the other train leaves. Run `BRIDGE CLOSE` after both exit. |
| `clip` | VGA clipping demo | Space toggles lines, circles and rectangles between fully visible and clipped positions at the four screen edges. Q quits. |
| `tiles` | VGA 8×8 tile demo | In mode 13h, move the train with A/D, toggle its XOR selection frame with X, and quit with Q. |
| `qdemo` | Native message queue demo | Build with `make qdemo.cmd` (Aztec C 4.3 toolchain). Run `QDEMO` under CCP/M-86 3.1 or Concurrent DOS 4.1 (BDOS `1431h` or `1441h`). |
| `ver` | Display OS and BDOS versions | On CCP/M 3.1 through Concurrent DOS 4.1, a `PCTmp` ancestor adds a `PC-MODE` line. The DOS counterpart, `dosver.com`, reports the DOS version and queries native BDOS on recognized PC-MODE, XM and DOS Plus hosts. |
| `mem` | Display available and system memory | DOS PC-MODE counterparts: `dosmem.com` uses the DOS 2+ resize-allocation probe when available, with a PSP fallback for DOS 1. Both show the BIOS conventional-memory total. |
| `ball` | CGA bouncing-ball demo | CP/M-86 assembly source in `ball.a86`; built with `asm86`, then `gencmd 8080`. CP/M-86 1.1 and DOS Plus use BIOS mode setup; CCP/M-86 3.1 and later Concurrent releases use XIOS console modes, BDOS keyboard/delay calls and CGA framebuffer drawing. Stock XIOS requires CGA; the patched CCP/M kernel also supports EGA/VGA. Press a normal key to exit. Based on https://www.z80cpu.eu/mirrors/klaw/bouncy.zip. |
| `ballc` | CGA bouncing-ball demo | Runtime graphics backend: BIOS on BDOS `22h`, `>=60h` or non-Concurrent `41h` (DOS Plus); XIOS on Concurrent `31h..5Fh`. |
| `mandel` | Mandelbrot set | ASCII by default. Use `mandel -g` or `mandel -G` for 640x480 VGA in 16 colors. Press any key to return to text mode, including during rendering. |
| `sine` | EGA sine wave demo | 640×350 sine plot with axes and labels. BIOS backend, or patched XIOS with EGA (>=128 KB)/VGA. |
| `rose` | VGA mystic rose demo | Mode 12h (640×480, 16 colours): all 45 chords between 10 points on a circle, coloured by span. BIOS backend, or patched XIOS with VGA. |
| `ripple` | VGA ripple demo | Mode 12h (640×480, 16 colours): coloured 3D ripple curves fading outward from a central crest, with hidden lines removed. BIOS backend, or patched XIOS with VGA. |
| `bwrose` | Hercules mystic rose demo | (720x348): all 45 chords between 10 points on a circle. |
| `getch` | Keyboard scanner | `dosgetch.com` is the DOS counterpart. |
| `zpdump` | Dump the zero page | `pspdump.com` is the DOS counterpart and supports `-c` to call DOS `int 21h` function `26h` before dumping the new PSP. |

The Make starters build and mount the tools disk on B: and the demos disk on C:.
A: boots directly from `ref/`. The DOS, DOS Plus, and Concurrent DOS 3.2 and
6.2 starters also mount the DOS-format disk on D:.

`make disks.zip` builds two 320 KB CP/M-86 floppies. Use `cpm86-bin.img`
for the command-line tools, `UTIL.LIB` and its C headers. Use `cpm86-demo.img`
for JOBCTL, JOBEXEC, QDEMO, the console and graphics demos, and sample files. The archive also includes the DOS-format
compatibility disk, `dos-bin.img`.

The C graphics library provides `gfx_mode`, `gfx_palette`, `gfx_palette_entry`,
`gfx_dac_entry`, `gfx_pixel` and `gfx_text`. See [Graphics compatibility and hardware limits](GRAPHICS.md)
for the OS routing, required adapters, supported modes and test coverage.

| Backend | Systems | Hardware limits |
| --- | --- | --- |
| BIOS | BDOS `22h`; BDOS `>=60h`, including Concurrent; non-Concurrent `41h` (DOS Plus) | BIOS sets modes; CGA modes can run on compatible EGA/VGA adapters. Native EGA modes need suitable hardware and BIOS support. |
| XIOS | Concurrent BDOS `31h..5Fh` | Stock path: modes 3/4/6 only. Stock CGA register programming requires a real or emulated CGA adapter; selecting VGA in the emulator does not supply this compatibility. |
| Patched XIOS | [ccpm86-kernel](https://github.com/tsupplis/ccpm86-kernel), EGA/VGA patch | Exception: CGA modes 4/6 run on EGA/VGA; native modes 0Dh/0Eh run on colour EGA, 10h (640x350, 16 colours) on EGA with at least 128 KB or VGA, and 11h/12h/13h on VGA. The library checks kernel capability first. |

Graphics memory is shared: exit the graphics application before switching
consoles. A normal key exits `ballc`, `sine`, `rose` and `ripple` and restores text mode.
`ball.cmd` is the separate assembly demo and does not use the C library.

`QDEMO` uses the same queue block layouts as the MP/M-86 MPMSTAT resident
process. It creates and opens a regular one-slot queue named `QDEMO41`, checks
empty and full responses, verifies the eight-byte payload after reading it
back, then deletes the queue and checks that it can no longer be opened.
Run one instance at a time. The demo uses conditional queue I/O so that empty
and full queues return immediately. The MP/M resident command dispatch and
console handoff are separate from these queue operations.

### Clock and Emulator Tools

| Group | Tools | Purpose and compatibility |
| --- | --- | --- |
| AT clock | `attime`, `atinit` | Synchronize the clock; `atinit` also displays a boot banner. PC/XT with an AT-compatible clock only. |
| RTC clock | `rtctime`, `rtcinit` | Synchronize the clock; `rtcinit` also displays a boot banner. Dallas clock at port `02C0h` by default. |
| PCE emulator | `pcetime`, `pceinit`, `pcever`, `pceexit`, `pcemnt` | Clock setup, boot banner, emulator version, emulator exit, and host disk-image mounting. PCE only. |

`atinit`, `rtcinit` and `pceinit` provide a quick configuration dump equivalent to what CP/M-86 1.1 displays on boot

```
CP/M-86 1.1, BDO 2.2
Hardware Configuration: 
 - System Memory: 640Kb
 - Available Memory: 607Kb
 - Math Coprocessor: No
 - Floppy Drive(s): 2
 - Hard Disk(s): 1
 - Parallel Port(s): 1
 - Serial Port(s): 2
Date now: 2021-9-27 22:17:39.0
```

All the C tools (rm, ls, mode, more, copycon, dump) benefit from the file specification pattern of Aztec C: [user]/[drive]:[filespec]. as well basic \<file and \>file redirects are supported.

## What CP/M-86?

Unless mentioned otherwise, all the tools are working on 
- CP/M-86 1.1 
- DOS Plus 1.2
- Personal CP/M 2.04
- Concurrent DOS 3.2, DOS 4.1 6.21

The file tools work on the following OSes, but hardware tools need care:
stock CCP/M generally prohibits direct BIOS calls. PCE host hooks are not BIOS
interrupts, so this restriction does not apply to the `pcetime` time source.
- Concurrent CP/M 3.0
- Concurrent CP/M 3.1

The clock tools distinguish Concurrent BDOS 3.0 from 3.1 and later.
On the tested CCP/M-86 1.0 image (BDOS `1430h`), the banners skip the
unsupported hardware dump with a message. `pceinit` still synchronizes from
the PCE clock; `attime` and `atinit` report unsupported AT RTC access without
calling the blocked BIOS interrupt.

`atinit` and `pceinit` read total memory, coprocessor presence, floppy/hard-disk
counts and port counts through XIOS equipment information on Concurrent systems
(system type `14h`, BDOS >= `31h`); CP/M and DOS Plus retain BIOS `INT 12h` and
`INT 11h`. Floppy counts decode the BIOS presence bit and zero-based count,
including zero and four drives. Concurrent disk counts also avoid `INT 13h`;
CP/M retains the BIOS disk-count call and DOS Plus retains its existing XIOS
path. On the supplied patched CCP/M 3.1 image, both banners now complete,
reporting 640 KB, no coprocessor, two floppies and zero hard disks.
`attime` also completes on that image because its RTC interrupt is preserved.
These results do not establish stock CCP/M 3.1 RTC compatibility.
All three tools also complete on DOS Plus 1.2, CDOS 3.2 and CDOS 4.1
(640 KB configured for 4.1), and CP/M-86 1.0/1.1. Both CP/M images use the
BIOS memory/equipment/disk-count path and report four floppies. The CP/M-86
1.0 image is identified as 1.1 by the existing banner because both return
BDOS `22h`; that label is not a kernel-version probe.
The tested configurations have no hard disk; nonzero hard-disk counts
have not been runtime-verified by these checks.

AT clock reads check BIOS errors before decoding and preserve the decoder's
registers. Both AT/RTC and PCE clock synchronization calculate Gregorian
leap days, including the 2000 and 2100 century rules. `mem` retains the
reported CCP/M memory size below its 640 KB display cap.

Those OSes work incredibly well on PCE on floppy and HD images. This emulator is simple, small and works a treat. Fantastic...

![SINE demo](images/sine.png)

<p align="center">
<img src="images/rose.png" alt="rose" width="48%">
<img src="images/ripple.png" alt="ripple" width="48%">
<br><sub>rose (mystic rose) &nbsp;·&nbsp; ripple (3D ripple curves)</sub>
</p>

![Black&White ROSE demo](images/bwrose.png)

![CP/M-86 1.1 Apps](images/cpmapps.png)

## PCE tools shortcuts

- pcetime has no option, It displays and sets up the clock using
    - BDOS Function 68h (T_SET) if BDOS >= 3.0 (Dates from 01/01/1978)
    - Using System Variable Control Block through BDOS Function 31h (S_SYSVAR) on BDOS= 2.2
- pcemnt needs to accomodate CCP uppercasing so an toggle character '^' is used to this effect:
    - /Mnt^/User/^JOhn/^test.img becomes /mnt/USERS/john/TEST.IMG

## Build Environment

For this cross development environment, please use (https://github.com/tsupplis/cpm86-crossdev). It comes with wrappers for all the tools necesary.

`make check-clock` runs focused assembly regressions with NASM and emu2:
clock error handling/register preservation, BDOS date stamps at leap-year
boundaries, BIOS/BDOS wait routing and timer wraparound, and memory-size
reporting. The date tests execute routines extracted from both clock sources;
the wait tests execute the built command. PCE clock include changes rebuild
both `pcetime` and `pceinit`.

`make check-asm` also checks BIOS keyboard routing and register preservation, and register/stack
preservation when program chaining fails. `bioskey()` returns -1 on
MP/M and Concurrent systems instead of invoking their unavailable BIOS
keyboard interrupt; use console input on those systems.

`make check-c` runs the keyboard checks and Aztec C/emu2 regressions for
system-clock seconds, signed epoch limits, environment comments at EOF,
heap-independent keyboard buffering, allocation failures, WC line endings
and hidden/system filtering, long dump offsets, and background colors.
WC counts CRLF as one line ending and also accepts CR-only and LF-only text.
The signed 32-bit epoch API returns `EPOCH_ERR` after
2038-01-19 03:14:07 UTC instead of wrapping.


## Test Environment

- CP/M-86 1.1 for IBM PC XT patched at https://github.com/tsupplis/cpm86-kernel
  - CP/M-86 1.1, CCP/M-86 3.1 and PCP/M-2.0 can be found on (http://www.cpm.z80.de)
  - DOS Plus 1.2 and Patched kernel can be found on (https://www.seasip.info/Cpm/dosplus.html)
- The Excellent PCE emulator (http://www.hampa.ch/pce/pce-ibmpc.html)
- The most excellent CLI emulator for DOS and CP/M-86 is available at https://github.com/johnsonjh/emu2-cpm86 and delivered as part of the crossdev project.
- mtools 4 and cpmtools 2.20

## Quick points on CP/M-86

Despite being a very primitive OS (in some cases actually enjoyably primitive...No time management at all outside of the clock, for example), it is possible to do quite an amount of things with a couple of good tools:
- DR CB86 2.0 (http://www.cpm.z80.de/binary.html)
- DR C86 1.11 (http://www.cpm.z80.de/binary.html)
- Aztec C 3.2 (Although Aztec C 3.4 or C 4.10 (ANSI) cross compilation from DOS is better) (https://www.aztecmuseum.ca/compilers.htm)
- Turbo Pascal 3.01A and Poly Pascal 3.1 (Turbo Pascal Sibling)
- RASM86 Macro Assembler (http://www.cpm.z80.de/binary.html)
- Microsoft Basic (http://www.retroarchive.org/cpm/lang/lang.htm) and Personal Basic Interpreters (http://www.cpm.z80.de/binary.html)
- PL/M-86 (Only cross compilation from DOS)

The big cool thing with this tiny OS is how small it is. I never configure more than 128K on my PCE VM and a single person can play as a hobbyist with it. As mention earlier it works also super well with the Just4Fun V20-MBC SBC (https://hackaday.io/project/170924-v20-mbc-a-v20-8088-8080-cpu-homebrew-computer).

It makes The early sources of MS-DOS as attractive. MS-DOS 2.X is far more flexible and has a bigger ecosystem than CP/M-86. This makes it more of a challenge ;-) 

DR tools are available through (http://www.cpm.z80.de/binary.html) and many other sources.
I found the last release of Turbo Pascal and Poly Pascal on a very exhaustive danish site focused on the RC700 series computers who are by the way also emulated by PCE. They are not PC compatible but both pascal are generic and work on the IBM PC based CP/M-86 family.
- (https://rc700.dk/software.php?name=RC750_TurboPascal_v3.01a)
- (https://rc700.dk/software.php?name=RC759_PolyPascal_v3.1) 

But the files need to be extracted from disk images using cpmtools using the following definition:

```
diskdef rc75x
  seclen 1024
  tracks 154
  sectrk 8
  blocksize 2048
  maxdir 512
  boottrk 4
  os 3
end
```

Turbo Pascal 3.01A is the last releasse on CP/M-86 (Don't forget to configure it using
tinst) and is in english. Poly pascal is also in english but the message file and the online help are in Danish. Not a big deal to translate them. Poly Pascal is really a twin, sibling or ancestor of Turbo Pascal. Kinda cool to play with it.

Macro assembler, C, Pascal, Structure Basic ... what else do we need?

Cross Compilation can be done either using DOS emulation (emu2, pce) or using a hybrid OS
- DOS Plus 1.2
- Concurrent DOS 6.21 XM

... run all the tools above (Both in their DOS and CP/M version) and you can test directly the cmd binaries.

A few CP/M-86 emulators for DOS exist (ame86.exe, cpm86.exe) unfortunately their sources
are not to be seen anywhere and they woulld need a bit of maintenance. only rudimentary
programs work.

Finally, Assembly using asm86 and gencmd can also be done but it needs to be done on CP/M environments (CP/M-80 or CPM-86 derivatives can be used)

It is a bit lacking on the tooling side though ... so I will port tools little by little for comfort sake.
- VE+ 2.03 (or better VE+ 2.33a) is really the only strong editor I found. (https://github.com/johnsonjh/vedit) 
- A VI like editor is available for CP/M-86 at https://github.com/tsupplis/cpm86-vi
- There is no real solid CP/M-86 emulation as mentioned... But piggy backing the INT E0H API end point on emu2 perhaps? after all the 2 CP/M-86 and DOS 1.1 APIs are pretty much aligned...

Still it is a funny bit of discovery and archeology...

## FAT SYSTEM/HIDDEN files

LS and RM group FAT SYSTEM or HIDDEN together for selection. Default LS/RM
omit that group; `-a` includes it. `ls -al` prints four separate flags in
D/S/H/R order (directory, system, hidden, read-only). `rm -f` clears only
READ-ONLY, so `rm -af` includes and removes protected group files after that
explicit RO override. Writable SYSTEM/HIDDEN files require only `rm -a`.
HIDDEN deletion requires the corrected CDOS BDOS 19 backend; older kernels
can still refuse it. No BDOS 230 calls are used.

The directory library recognizes the actual FAT metadata marker before
reading flag bytes 16/17, and stores HIDDEN in a separate structure field.
CP/M-86 and CCP/M-86 retain their existing SYSTEM/RO semantics; their
allocation-map bytes are not decoded as FAT flags. Rebuild tools using
`dirent_t` with the updated header/library; previously linked binaries
remain independent. Directories remain excluded by RM's file-only scan.

Verification: disposable live tests cover FAT normal/SYSTEM/HIDDEN/READ-ONLY
listing and deletion, plus original CP/M-86 1.1 and CCP/M-86 3.1 SYSTEM/RO
selection and force deletion. No BDOS 230 dependency is introduced.

### Regression and disk images

Run `make test` for the host and emu2 suites. The segment fixture supplies
the CP/M-86 descriptor lengths for the allocated EXTRA and AUX1 groups.
Run `make check-seg-pce` to test the descriptors written by the actual CP/M-86
loader. Set `PCE` to select the emulator executable. Run `make dist`
to build the archives and the 320 KiB CP/M and DOS data disks. Disk creation
uses Python 3, cpmtools and mtools. Interactive PCE sessions are available
with `make cpmtest`, `make ccpmtest`, `make cdos32test`, `make cdos41test`,
`make cdos62test`, `make dosplus` and `make dostest`. Their boot disks and firmware are in `ref/` and `rom/`.

---

| Project | Description |
|---------|-------------|
| [cpm86-kernel](https://github.com/tsupplis/cpm86-kernel)     | CP/M-86 1.1 distribution rebuilt from patched and reconstituted sources |
| [cpm80-kernel](https://github.com/tsupplis/cpm80-kernel)     | CP/M-80 2.2 distribution for v20 rebuilt from patched and reconstituted sources |
| [mpm80-kernel](https://github.com/tsupplis/mpm80-kernel)     | MP/M-80 II 2.0 distribution for v20 rebuilt from patched and reconstituted sources |
| [ccpm86-kernel](https://github.com/tsupplis/ccpm86-kernel)         | CCP/M-86 3.1 distribution rebuilt from patched and reconstituted sources |
| [cdos41-kernel](https://github.com/tsupplis/cdos41-kernel)         | Concurrent DOS 4.1 distribution rebuilt from patched and reconstituted sources |
| [cpm86-speedstart](https://github.com/tsupplis/cpm86-speedstart)     | CP/M-86 speedstart example and reconstituted sources |
| [cpm86-crossdev](https://github.com/tsupplis/cpm86-crossdev) | Unix CP/M-86 cross development project (compilers, emulation and tools) |
| [cpm86-hacking](https://github.com/tsupplis/cpm86-hacking)   | CP/M-86 miscellaneous tools and PCE emulator helpers |
| [cpm86-cmdtools](https://github.com/tsupplis/cpm86-cmdtools) | CP/M-86 `.cmd` file manipulation tools |
| [cpm86-ports](https://github.com/tsupplis/cpm86-ports)       | CP/M-86 application ports in C and assembler |
| [cpm86-vi](https://github.com/tsupplis/cpm86-vi)             | STevie vi port for CP/M-86 and PC-DOS |
| [cpm86-msbasic](https://github.com/tsupplis/cpm86-msbasic)   | A recreaction of msbasic-86 for CP/M-86 and PC-DOS 1.1 from gwbasic sources |
| [cpm86-menu](https://github.com/tsupplis/cpm86-menu)   | A submit replacement and a menu system for submit orchestration for CP/M-86 1.1 |
| [cpm86-make](https://github.com/tsupplis/cpm86-make)   | A simple submit based make tool for CP/M-86 |
| [pcdos11-hacking](https://github.com/tsupplis/pcdos11-hacking) | PC-DOS 1.1 distribution, tools and notes |
| [msdos40-kernel](https://github.com/tsupplis/msdos40-kernel) | MS-DOS 4.0 distribution, tools and notes |

---

## License

The whole repository is under MIT [License](LICENSE.md) unless specified otherwise in a subdirectory.


