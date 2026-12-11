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
    rose.cmd bwrose.cmd ripple.cmd qdemo.cmd bridge.cmd jobctl.cmd jobexec.cmd
LIBFILES=util.lib $(wildcard *.h)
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

dos-bin.zip cpm86-bin.zip pce-bin.zip: binaries
	rm -f pce-bin.zip
	zip pce-bin.zip $(PCETOOLS) 
	rm -f cpm86-bin.zip
	zip cpm86-bin.zip $(CPM86TOOLS) $(CPM86DEMOS)
	rm -f dos-bin.zip
	zip dos-bin.zip $(DOSTOOLS) 

dos-bin.img: dostest.img
	cp $< $@

cpm86-bin.img: cpmtest.img
	cp $< $@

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

dosgetch.o: getch.c
	$(CC) $(DOS_CFLAGS) -c -o $@ $<

getch.cmd: getch.o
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
	$(LD) $(CPM86_LDFLAGS) -o $@ $<

dump.cmd: dump.o
	$(LD) $(CPM86_LDFLAGS) -o $@ $<

mandel.cmd: mandel.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^ -mfloat=auto -lm

mandel.o: mandel.c gfx.h
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

ballc.cmd: ballc.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^

ballc.o: ballc.c gfx.h
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

sine.cmd: sine.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^ -mfloat=auto -lm

sine.o: sine.c gfx.h
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

rose.cmd: rose.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^ -mfloat=auto -lm

rose.o: rose.c gfx.h
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

ripple.cmd: ripple.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^ -mfloat=auto -lm

ripple.o: ripple.c gfx.h conio.h
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

bwrose.cmd: bwrose.o util.lib
	$(LD) $(CPM86_LDFLAGS) -o $@ $^ -mfloat=auto -lm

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

more.cmd: more.o
	$(LD) $(CPM86_LDFLAGS) -o $@ $<

util.lib: queue.o qcall.o cmdseg.o spawn.o util.o conio.o dirent.o dpb.o debug.o time.o os.o gfx.o gfxbios.o sub.o subfile.o
	rm -f $@
	$(AR) $@ $^

conio.o: conio.c conio.h util.h

gfx.o: gfx.c gfx.h util.h conio.h
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

gfxbios.o: gfx.asm
	$(CC) $(CPM86_CFLAGS) -c -o $@ $<

os.o: os.asm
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

attime.obj: time.a86 baselib.a86 tinylib.a86 clock.a86
	$(RASM86) $< $$ pz sz iatdef.a86
	mv time.obj attime.obj

rtctime.obj: time.a86 baselib.a86 tinylib.a86 clock.a86
	$(RASM86) $< $$ pz sz irtcdef.a86
	mv time.obj rtctime.obj

mem.obj: mem.a86 tinylib.a86

atinit.obj: init.a86 baselib.a86 tinylib.a86 clock.a86
	$(RASM86) $< $$ pz sz iatdef.a86
	mv init.obj atinit.obj

rtcinit.obj: init.a86 baselib.a86 tinylib.a86 clock.a86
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
	$(RM) cpmtest.img ccpmtest.img cpm86-bin.img cpm86-demo.img dostest.img dos-bin.img
	(cd pce;$(MAKE) clean)


dostest.img: binaries Makefile
	@set -e; work=$$(mktemp -d ./.media.XXXXXXXX); trap 'rm -rf "$$work"' EXIT; \
	mformat -C -i "$$work/dos.img" -t 40 -h 2 -s 8 ::; \
	mcopy -o -i "$$work/dos.img" $(DOSTOOLS) $(CPM86TOOLS) $(filter-out qdemo.cmd bridge.cmd jobctl.cmd jobexec.cmd,$(CPM86DEMOS)) ::; \
	mv "$$work/dos.img" $@

cpmtest.img: MEDIA_FILES=$(PCETOOLS) $(CPM86TOOLS) $(EXTRAS) $(LIBFILES)
cpmtest.img: binaries $(LIBFILES)
cpm86-demo.img: MEDIA_FILES=$(CPM86DEMOS) $(DEMODATA)
cpm86-demo.img: $(CPM86DEMOS) $(DEMODATA)

cpmtest.img cpm86-demo.img: Makefile diskdefs ref/bootsect.bin ref/loader.bin tools/pack_floppy_320.py tools/pack_floppy_order.py
	@set -e; work=$$(mktemp -d ./.media.XXXXXXXX); trap 'rm -rf "$$work"' EXIT; \
	python3 tools/pack_floppy_320.py "$$work/logical.img" --format cpm86-320 --boot ref/bootsect.bin --loader ref/loader.bin; \
	cpmcp -f cpm86-320 "$$work/logical.img" $(MEDIA_FILES) 0:; \
	python3 tools/pack_floppy_order.py twist "$$work/logical.img" "$$work/physical.img"; \
	mv "$$work/physical.img" $@

.PHONY: test dosplus
test: check-c check-ball check-asm check-ripple check-seg-fixture

ccpmtest: cpmtest.img
	@./ccpm86

cpmtest: cpmtest.img
	@./cpm86

dosplus: cpmtest.img dostest.img
	@./dosplus

cdos41test: cpmtest.img dostest.img
	@./cdos41

dostest: dostest.img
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

# Rebuild directory clients whenever the shared entry layout changes.
ls.o rm.o wc.o dirent.o: dirent.h util.h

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
