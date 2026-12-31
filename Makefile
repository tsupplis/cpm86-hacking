CC=aztec43_acc
LD=aztec43_acc
AR=aztec43_lib
ASM86=cpm86_asm86
GENCMD=cpm86_gencmd
MASM=pcdev_masm
LINK=pcdev_link
EXE2BIN=pcdev_exe2bin
CPM86_CFLAGS=-target=cpm86 -I. -squeeze
CPM86_LDFLAGS=-target=cpm86
DOS_CFLAGS=-target=dos1 -I. -squeeze
DOS_LDFLAGS=-target=dos1
LINK86=pcdev_linkcmd
RASM86=pcdev_rasm86
RM=rm -f

CPM86TOOLS=rm.cmd more.cmd copycon.cmd dump.cmd mode.cmd ls.cmd \
    cls.cmd pause.cmd reboot.cmd ver.cmd touch.cmd wc.cmd \
    atinit.cmd attime.cmd printenv.cmd mem.cmd zpdump.cmd wait.cmd prepoch.cmd
CPM86DEMOS=ciotest.cmd getch.cmd ball.cmd ballc.cmd mandel.cmd sine.cmd \
    rose.cmd bwrose.cmd ripple.cmd tiles.cmd clip.cmd qdemo.cmd bridge.cmd jobctl.cmd jobexec.cmd
LIBFILES=util.lib $(filter-out gfxpriv.h,$(wildcard *.h))
DEMODATA=test.txt startup.0 env.dat
DOSTOOLS=dosver.com dosenv.com pspdump.com dosmem.com \
    dosgetch.com
EXTRAS=clsansi.cmd rtctime.cmd rtcinit.cmd
PCETOOLS=pce/pceexit.cmd pce/pcever.cmd pce/pcemnt.cmd pce/pcetime.cmd \
    pce/pceinit.cmd

all: binaries

binaries: $(CPM86TOOLS) $(CPM86DEMOS) $(DOSTOOLS) $(EXTRAS)
	(cd pce;$(MAKE) binaries)

dist: cpm86-lib.zip cpm86-bin.zip pce-bin.zip dos-bin.zip disks.zip

disks.zip: cpm86-bin.img cpm86-demo.img dos-bin.img
	zip $@ $^

cpm86-lib.zip: $(LIBFILES)
	rm -f cpm86-lib.zip
	zip cpm86-lib.zip $(LIBFILES)

dos-bin.zip: $(DOSTOOLS) Makefile
	$(RM) $@
	zip $@ $(DOSTOOLS)

cpm86-bin.zip: $(CPM86TOOLS) $(CPM86DEMOS) Makefile
	$(RM) $@
	zip $@ $(CPM86TOOLS) $(CPM86DEMOS)

pce-bin.zip: binaries
	$(RM) $@
	zip $@ $(PCETOOLS)

clsansi.cmd: clsansi.h86
	$(GENCMD) $< 8080

clsansi.h86: clsansi.a86
	$(ASM86) $< 

cls.cmd: cls.h86
	$(GENCMD) $< 8080

cls.h86: cls.a86
	$(ASM86) $< 

wc.cmd: wc.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

prepoch.cmd: prepoch.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

printenv.cmd: printenv.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

dosgetch.com: dosgetch.o
	$(LD) $(DOS_LDFLAGS) -o $@ $^

dosgetch.o: getch.c conio.h
	$(CC) $(DOS_CFLAGS) -c -o $@ $<

getch.cmd: getch.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

ls.cmd: ls.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

ciotest.cmd: ciotest.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

jobctl.cmd: jobctl.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

jobexec.cmd: jobexec.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

jobctl.o: jobctl.c util.h queue.h
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

jobexec.o: jobctl.c util.h queue.h
	$(CC) $(CPM86_CFLAGS) -DJOBEXEC -c -o $@ $<

bridge.cmd: bridge.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

bridge.o: bridge.c util.h queue.h

qdemo.o queue.o: queue.h

qdemo.cmd: qdemo.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

qcall.o: qcall.asm
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

cp.cmd: cp.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

touch.cmd: touch.o
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

rm.cmd: rm.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

copycon.cmd: copycon.o
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

dump.cmd: dump.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

mandel.cmd: mandel.o util.lib Makefile
	$(LD) $(CPM86_LDFLAGS) -o $@ $(filter-out Makefile,$^) -mfloat=auto -lm

mandel.o: mandel.c conio.h gfx.h
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

ballc.cmd: ballc.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

ballc.o: ballc.c gfx.h
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

sine.cmd: sine.o util.lib Makefile
	$(LD) $(CPM86_LDFLAGS) -o $@ $(filter-out Makefile,$^) -mfloat=auto -lm

sine.o: sine.c gfx.h
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

rose.cmd: rose.o util.lib Makefile
	$(LD) $(CPM86_LDFLAGS) -o $@ $(filter-out Makefile,$^) -mfloat=auto -lm

rose.o: rose.c gfx.h
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

clip.cmd: clip.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

clip.o: clip.c gfx.h conio.h

tiles.cmd: tiles.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

tiles.o: tiles.c gfx.h conio.h

ripple.cmd: ripple.o util.lib Makefile
	$(LD) $(CPM86_LDFLAGS) -o $@ $(filter-out Makefile,$^) -mfloat=auto -lm

ripple.o: ripple.c gfx.h conio.h
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

bwrose.cmd: bwrose.o util.lib Makefile
	$(LD) $(CPM86_LDFLAGS) -o $@ $(filter-out Makefile,$^) -mfloat=auto -lm

bwrose.o: bwrose.c gfx.h
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<
	
ball.cmd: ball.h86
	$(GENCMD) $< 8080

ball.h86: ball.a86
	$(ASM86) $<

wait.cmd: wait.h86
	$(GENCMD) $< 8080

wait.h86: wait.a86
	$(ASM86) $<

mode.cmd: mode.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

more.cmd: more.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

# lb.exe receives a DOS command tail. Keep each batch short and put
# callers before their dependencies for the single-pass Aztec linker.
# Each os*.asm module is one service, so a program links only what it calls.
UTIL_C = shapes.o gfxline.o gfxscan.o gfx.o gfxdraw.o queue.o qcall.o cmdseg.o spawn.o util.o conio.o
UTIL_IO = dirent.o dpb.o debug.o time.o subfile.o sub.o gfxrun.o gfxrow.o gfxbios.o
UTIL_OS = osclock.o osmode.o oscli.o osproc.o ospcmode.o ossub.o
UTIL_SYS = osccpdrv.o osdrive.o osdelay.o oskey.o osver.o osgate.o
UTIL_OBJS = $(UTIL_C) $(UTIL_IO) $(UTIL_OS) $(UTIL_SYS)

util.lib: $(UTIL_OBJS) Makefile
	@set -e; work=$$(mktemp -d ./.lib.XXXXXXXX); trap 'rm -rf "$$work"' EXIT; \
	cp $(UTIL_OBJS) "$$work"; \
	(cd "$$work" && $(AR) util.lib $(UTIL_C) && \
	$(AR) util.lib -a $(basename $(lastword $(UTIL_C))) $(UTIL_IO) && \
	$(AR) util.lib -a $(basename $(lastword $(UTIL_IO))) $(UTIL_OS) && \
	$(AR) util.lib -a $(basename $(lastword $(UTIL_OS))) $(UTIL_SYS)); \
	mv "$$work/util.lib" $@

conio.o: conio.c conio.h util.h

shapes.o: shapes.c gfxpriv.h gfx.h

gfxline.o: gfxline.c gfxpriv.h gfx.h

gfxrun.o: gfxrun.asm
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

gfxscan.o: gfxscan.c gfxpriv.h gfx.h

gfxrow.o: gfxrow.asm
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

gfxdraw.o: gfxdraw.c gfxpriv.h gfx.h

gfx.o: gfx.c gfx.h gfxpriv.h util.h conio.h
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

gfxbios.o: gfx.asm
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

$(UTIL_OS) $(UTIL_SYS): %.o: %.asm
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

zpdump.cmd: zpdump.o
	$(LD) $(CPM86_LDFLAGS) -o $@ $<

zpdump.o: pspdump.c
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<
	
pspdump.com: pspdump.o
	$(LD) $(DOS_LDFLAGS) -o $@ $<

pspdump.o: pspdump.c
	$(CC) $(DOS_CFLAGS) -c -o $@ $<

dosenv.com: dosenv.exe
	$(EXE2BIN) dosenv.exe dosenv.com

dosenv.exe: dosenv.obj
	$(LINK) dosenv \;

dosenv.obj: dosenv.asm
	$(MASM) dosenv \;

ls.c: dirent.h debug.h

dirent.c: dirent.h debug.h

debug.c: debug.h

rm.c: dirent.h


ver.obj: ver.a86 tinylib.a86

attime.obj: time.a86 baselib.a86 tinylib.a86 clock.a86 atdef.a86
	$(RASM86) $< $$ pz sz iatdef.a86
	mv time.obj attime.obj

rtctime.obj: time.a86 baselib.a86 tinylib.a86 clock.a86 rtcdef.a86 | attime.obj
	$(RASM86) $< $$ pz sz irtcdef.a86
	mv time.obj rtctime.obj

mem.obj: mem.a86 tinylib.a86

atinit.obj: init.a86 baselib.a86 tinylib.a86 clock.a86 atdef.a86
	$(RASM86) $< $$ pz sz iatdef.a86
	mv init.obj atinit.obj

rtcinit.obj: init.a86 baselib.a86 tinylib.a86 clock.a86 rtcdef.a86 | atinit.obj
	$(RASM86) $< $$ pz sz irtcdef.a86
	mv init.obj rtcinit.obj

dosmem.com: dosmem.exe
	$(EXE2BIN) dosmem.exe dosmem.com

dosmem.exe: dosmem.obj
	$(LINK) dosmem \;

dosmem.obj: dosmem.asm
	$(MASM) dosmem \;


dosver.com: dosver.exe
	$(EXE2BIN) dosver.exe dosver.com

dosver.exe: dosver.obj
	$(LINK) dosver \;

dosver.obj: dosver.asm
	$(MASM) dosver \;

%.cmd: %.obj
	$(LINK86) $* '[$$sz]'
	[ -f "$@" ]

%.obj: %.a86
	$(RASM86) $< $$ pz sz
	[ -f "$@" ]

%.o: %.c
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<
	[ -f "$@" ]

clean:
	$(RM) *.o *.h86 *.log *.sym *.prn *.lst *.obj $(CPM86TOOLS) $(DOSTOOLS) $(CPM86DEMOS) util.lib
	$(RM) dosver.exe $(EXTRAS)
	$(RM) cpm86-bin.img cpm86-demo.img dos-bin.img
	(cd pce;$(MAKE) clean)


dos-bin.img: binaries Makefile
	@set -e; work=$$(mktemp -d ./.media.XXXXXXXX); trap 'rm -rf "$$work"' EXIT; \
	mformat -C -i "$$work/dos.img" -t 40 -h 2 -s 8 ::; \
	mcopy -o -i "$$work/dos.img" $(DOSTOOLS) $(CPM86TOOLS) $(filter-out tiles.cmd clip.cmd qdemo.cmd bridge.cmd jobctl.cmd jobexec.cmd,$(CPM86DEMOS)) ::; \
	mv "$$work/dos.img" $@

cpm86-bin.img: MEDIA_FILES=$(PCETOOLS) $(CPM86TOOLS) $(EXTRAS) $(LIBFILES) dosver.com dosmem.com dosenv.com
cpm86-bin.img: binaries $(LIBFILES)
cpm86-demo.img: MEDIA_FILES=$(CPM86DEMOS) $(DEMODATA)
cpm86-demo.img: $(CPM86DEMOS) $(DEMODATA)

cpm86-bin.img cpm86-demo.img: Makefile diskdefs ref/bootsect.bin ref/loader.bin tools/pack_floppy_320.py tools/pack_floppy_order.py
	@set -e; work=$$(mktemp -d ./.media.XXXXXXXX); trap 'rm -rf "$$work"' EXIT; \
	python3 tools/pack_floppy_320.py "$$work/logical.img" --format cpm86-320 --boot ref/bootsect.bin --loader ref/loader.bin; \
	cpmcp -f cpm86-320 "$$work/logical.img" $(MEDIA_FILES) 0:; \
	python3 tools/pack_floppy_order.py twist "$$work/logical.img" "$$work/physical.img"; \
	mv "$$work/physical.img" $@

.PHONY: test cpmtest ccpmtest cdos32test cdos41test cdos62test dosplus dostest
test: check-c check-ball check-asm check-ripple check-seg-fixture

cpmtest ccpmtest cdos32test cdos41test cdos62test dosplus dostest: cpm86-bin.img cpm86-demo.img
cdos32test cdos62test dosplus dostest: dos-bin.img

ccpmntest:
	@./ccpm86n

ccpmtest:
	@./ccpm86

cpmtest:
	@./cpm86

cdos32test:
	@./cdos32

cdos41test:
	@./cdos41

cdos62test:
	@./cdos62

dosplus:
	@./dosplus

dostest:
	@./dos

.PHONY: test-keys
test-keys:
	python3 testkeys.py

.PHONY: check-c
check-c: test-keys
	python3 tools/testc.py

.PHONY: check-ball
check-ball: ball.cmd
	python3 tools/testball.py

.PHONY: check-asm check-clock
check-asm: check-clock
	python3 tools/testasm.py

check-clock: wait.cmd
	python3 tools/testclock.py

# C headers used by implicit object recipes and by the demo sources above.
sub.o subfile.o: sub.h
debug.o dirent.o: debug.h
copycon.o dirent.o ls.o printenv.o rm.o touch.o wc.o: dirent.h
dump.o ls.o more.o ballc.o bwrose.o ciotest.o getch.o mode.o rose.o sine.o: conio.h
ballc.o bwrose.o copycon.o dirent.o dpb.o ls.o mode.o prepoch.o printenv.o \
    rm.o rose.o sine.o spawn.o time.o touch.o util.o: util.h

.PHONY: check-ripple
check-ripple: ripple.cmd
	python3 tools/testrip.py

cmdseg.o: cmdseg.c cmdseg.h

.PHONY: check-seg
check-seg:
	python3 tools/testseg.py

.PHONY: check-seg-fixture check-seg-pce
check-seg-fixture:
	python3 tools/testseg.py --fixture

check-seg-pce:
	python3 tools/testseg.py --pce

.PHONY: check-shapes-pce
check-shapes-pce: util.lib
	python3 tools/testshp.py

# The line loop of gfxrun.asm against the textbook line, without an adapter.
.PHONY: check-run
check-run:
	python3 tools/testrun.py

.PHONY: check-shapes
test: check-shapes check-run check-sub-link
check-shapes:
	@tmp=$$(mktemp -d) && trap 'rm -rf "$$tmp"' EXIT && \
	    cc -I. shapes.c gfxline.c tools/shpunit.c -o "$$tmp/shpunit" && "$$tmp/shpunit"

# Link from the published archive alone, just as a downstream client does.
.PHONY: check-sub-link
check-sub-link: util.lib
	@set -e; work=$$(mktemp -d ./.link.XXXXXXXX); trap 'rm -rf "$$work"' EXIT; \
	cp util.lib sub.h "$$work"; \
	printf '%s\n' '#include "sub.h"' 'int main(void) { return sub_load("TEST.SUB") < 0; }' > "$$work/sublink.c"; \
	(cd "$$work" && $(LD) $(CPM86_LDFLAGS) -I. -o sublink.cmd sublink.c util.lib); \
	echo "PASS: standalone submit reader links from util.lib"
