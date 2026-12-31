# X16 Logo — build for the Commander X16 (llvm-mos) and for the host (native cc).
#
#   make              build both targets
#   make x16          build/x16/LOGO.PRG + LOGO.BNK (banked code), SELFTEST.PRG
#   make host         build/host/logo  (./logo --selftest for the smoke test)
#   make test         host build + tests/
#   make gc-stress    tests/ with a GC before every allocation (audits; ~2 min;
#                     gc.lg's "nodes > 30000" fails on the smaller heap)
#   make run          launch LOGO.PRG in x16emu
#   make emu-test     run SELFTEST.PRG in x16emu unattended
#   make emu-logo-test  run tests/*.lg in x16emu and compare with the host results
#   make emu-logoforth-test  the same for Logo with Forth inside (LOGO_FORTH=1): tests/logoforth/
#   make emu-sdcard-test  long file names on the ROM's own DOS (an SD card
#                     image; x16emu's -fsroot card takes 79 characters):
#                     tests/sdcard, forth/tests/sdcard, tests/logoforth/sdcard
#   make size         section sizes of the X16 build
#   make ucb-compare  compare tests/*.lg with UCBLogo (docs/UCBLOGO.md)
#
# On the X16, LOGO.PRG and LOGO.BNK must be in the same directory.
# Per-machine paths (LLVM_MOS, X16EMU) belong in config.local.mk (git-ignored);
# see config.local.mk.example.

-include config.local.mk

LLVM_MOS ?= $(HOME)/opt/llvm-mos
X16EMU   ?= x16emu
UCBLOGO  ?= ucblogo
HOST_CC  ?= cc

X16_CC   := $(LLVM_MOS)/bin/mos-cx16-clang
OBJCOPY  := $(LLVM_MOS)/bin/llvm-objcopy
OBJDUMP  := $(LLVM_MOS)/bin/llvm-objdump

BUILD     := build
X16_DIR   ?= $(BUILD)/x16
X16_EXTRA ?=
X16_PRG   := $(X16_DIR)/LOGO.PRG
X16_BNK   := $(X16_DIR)/LOGO.BNK
X16_TEST  := $(BUILD)/x16/SELFTEST.PRG
X16_LD    := src/hal/x16/logo.ld
X16_BANKS := 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25  # banks linked from the ELF
ifdef LOGO_FORTH
X16_BANKS += 26 27 28 29 30 31 32   # Forth's core (make LOGO_FORTH=1)
endif
# LOGO.BNK holds banks 1-25 in order; bank 5 (BANK_SPRITES) is the turtle
# images (x16-kit/turtle/sprites/TURTLES.BIN, included by x16/motion.s) and then the
# motion task's code. CODE_BANKS in src/core/bank.h counts them all.
X16_BNK_IMAGES = $(foreach b,$(X16_BANKS),$(X16_DIR)/bank$(b).bin)
HOST_BIN  := $(BUILD)/host/logo

COMMON_SRC := $(wildcard src/*.c src/core/*.c src/prims/*.c src/services/*.c src/hal/*.c)
# x16-kit/: parts released on their own (docs/MODULES.md); the build uses
# them from there, so the project and the kit never differ
KIT_GFX    := $(wildcard x16-kit/gfx/*.c)
KIT_PSG    := x16-kit/psg/psg.c x16-kit/psg/psg_res.c x16-kit/psg/psg_voices.c x16-kit/psg/psg_host.c
KIT_FM     := x16-kit/fm/fm.c x16-kit/fm/fm_bgtext.c x16-kit/fm/fmv.c x16-kit/fm/fmv_lfo.c x16-kit/fm/fm_host.c
KIT_SPRITE := x16-kit/sprite/sprite.c
KIT_SPRITE_HOST := x16-kit/sprite/sprite_motion.c   # host only: the X16 has Logo's own C (motion_res.c)
KIT_TURTLE := x16-kit/turtle/turtle.c x16-kit/turtle/turtle_lines.c x16-kit/turtle/turtle_many.c \
              x16-kit/turtle/turtle_sprite.c x16-kit/turtle/turtle_sprite_host.c
KIT_INPUT  := x16-kit/input/input.c x16-kit/input/input_host.c
KIT_EDIT   := x16-kit/edit/edit.c x16-kit/edit/edit_buf.c
KIT_CONSOLE := x16-kit/console/console_text.c   # (x16-kit/console/console.c: the X16's)
KIT_SONG   := x16-kit/song/song.c x16-kit/song/song_kit.c x16-kit/song/song_drums.c x16-kit/song/song_host.c
KIT_SRC    := x16-kit/float/float.c x16-kit/banks/far_tramp.s $(KIT_GFX) x16-kit/vsync/vsync.S \
              $(KIT_PSG) x16-kit/psg/psg_task.S x16-kit/psg/psg_vtask.S $(KIT_FM) x16-kit/fm/fm_rom.S \
              x16-kit/fm/fm_task.S x16-kit/fm/fmv_rom.S x16-kit/fm/fmv_task.S \
              $(KIT_SONG) x16-kit/song/song_task.S x16-kit/song/song_events.S \
              $(KIT_INPUT) x16-kit/input/input_task.S $(KIT_TURTLE) $(KIT_SPRITE) x16-kit/sprite/sprite_motion.S \
              $(KIT_EDIT) x16-kit/edit/edit_screen.c $(KIT_CONSOLE) x16-kit/console/console.c x16-kit/dos/dos.c
X16_SRC    := $(COMMON_SRC) $(wildcard src/core/*.s src/hal/x16/*.c src/hal/x16/*.s) $(KIT_SRC)
HOST_SRC   := $(COMMON_SRC) $(wildcard src/hal/host/*.c) $(KIT_GFX) $(KIT_PSG) $(KIT_FM) $(KIT_SONG) $(KIT_INPUT) $(KIT_TURTLE) $(KIT_SPRITE) $(KIT_SPRITE_HOST) $(KIT_EDIT) x16-kit/edit/edit_screen_host.c $(KIT_CONSOLE)
ALL_DEPS   := $(shell find src -type f) $(KIT_SRC) $(wildcard x16-kit/gfx/*.h x16-kit/vsync/*.h x16-kit/psg/*.h x16-kit/fm/*.h x16-kit/song/*.h x16-kit/input/*.h x16-kit/turtle/*.h x16-kit/sprite/*.h x16-kit/edit/*.h x16-kit/console/*.h x16-kit/dos/*.h) x16-kit/banks/banks.h x16-kit/banks/bankload.h \
              x16-kit/emutest/emutest.h x16-kit/banks/pack_banks.py x16-kit/banks/check_banks.py \
              tools/banks_config.py Makefile \
              x16-kit/turtle/sprites/TURTLES.BIN
LIB_LG     := $(wildcard lib/LOGOLIB/*.LG)
LIB_INDEX  := lib/LOGOLIB/INDEX.TXT   # LIBRARY's list (tools/make_lib_index.py)
LIB_HELP   := lib/LOGOLIB/HELP.TXT lib/LOGOLIB/HELP.IDX   # HELP's text (tools/make_help.py)
LIB_FILES  := $(LIB_LG) $(LIB_INDEX) $(LIB_HELP)
# Logo with Forth's library files besides (make LOGO_FORTH=1): FORTHHELP
# and the Forth word reference it reads (FORTH.PRG's HELP files)
FORTH_LIB_FILES := lib/FORTHLIB/FORTHHELP.LG lib/FORTHLIB/FX.LG lib/FORTHLIB/UNFX.LG forth/help/FHELP.TXT forth/help/FHELP.IDX
ifdef LOGO_FORTH
LIB_FILES  += $(FORTH_LIB_FILES)
endif
# library files only the tests use (tests/autoload.lg)
TEST_LIB_FILES := $(wildcard tests/LOGOLIB/*.LG)

WARN        := -Wall -Wextra
# make LOGO_FORTH=1 (phase 4, step 3c): Logo with Forth's core in banks
# 26-32 (src/forth/logo_forth_banks.h). The core is compiled apart, with
# Forth's own include path (its config headers share Logo's names), to
# LTO objects that Logo's link takes in; Logo's side is src/forth/.
ifdef LOGO_FORTH
FORTH_CORE_C := fcore sys sys2 sys3 sys4 sys5 hdr18 far17   # (not fbank: src/forth/lforth.c)
FORTH_CORE_S := resident kernel
FORTH_OBJ_DIR = $(X16_DIR)/forthcore
FORTH_OBJS = $(foreach f,$(FORTH_CORE_C) $(FORTH_CORE_S),$(FORTH_OBJ_DIR)/$(f).o)
# Forth's zero page (13 bytes): f_dsp f_lsp f_tmp f_fp f_ip f_lim (its data stack is
# f_stack, absolute,X); its input line, ACCEPT's line and its two name
# buffers in Logo's REPL line (src/core/repl.c), idle while FORTH runs
LOGO_FORTH_FLAGS := -DLOGO_FORTH -mreserve-zp=13 -Iforth/src -Isrc/forth
# the test build: a simulated STOP key the tests can arm (resident.s
# r_teststop), as x16emu's typed keys never reach the key handler
ifneq ($(findstring LOGO_TEST_FILE,$(X16_EXTRA)),)
FORTH_CORE_SDEFS := -Wa,--defsym,FORTH_TEST_STOP=1
endif
LOGO_FORTH_LDFLAGS := -Wl,--defsym=tib=repl_line -Wl,--defsym=forth_accept_line=repl_line+160 \
	-Wl,--defsym=err_name=repl_line+320 -Wl,--defsym=hname=repl_line+352
FORTH_CORE_FLAGS = -Oz -flto -DFORTH_IN_LOGO -Isrc/forth -Iforth/src -Ix16-kit/console
endif
X16_CFLAGS  := -std=c23 $(WARN) -Isrc -Ix16-kit/gfx -Ix16-kit/vsync -Ix16-kit/psg -Ix16-kit/fm -Ix16-kit/song -Ix16-kit/input -Ix16-kit/turtle -Ix16-kit/sprite -Ix16-kit/edit -Ix16-kit/console -Ix16-kit/dos -DHAL_X16 -Oz -flto $(X16_EXTRA) $(LOGO_FORTH_FLAGS)
X16_LDFLAGS :=
# -ffp-contract=off: no fused multiply-add, so floats round as on the X16
HOST_CFLAGS := -std=c2x $(WARN) -Isrc -Ix16-kit/gfx -Ix16-kit/psg -Ix16-kit/fm -Ix16-kit/song -Ix16-kit/input -Ix16-kit/turtle -Ix16-kit/sprite -Ix16-kit/edit -Ix16-kit/console -Ix16-kit/dos -DHAL_HOST -O1 -g -ffp-contract=off \
               -fsanitize=address,undefined -fno-omit-frame-pointer

# a target whose recipe fails (a size or bank check) is deleted, so a
# later make never uses a program that failed its checks
.DELETE_ON_ERROR:

.PHONY: all x16 host test check-guide gc-stress run cart run-cart emu-test emu-cart-test emu-logo-test emu-logoforth-test kit-test forth-test forth-suite forth-run size bank-inventory clean ucb-compare vscode screenshots check-format

all: x16 host

x16: $(X16_PRG) $(X16_BNK) $(X16_TEST)
host: $(HOST_BIN)

ifdef LOGO_FORTH
$(FORTH_OBJ_DIR)/%.o: forth/src/%.c $(wildcard forth/src/*.h src/forth/*.h)
	@mkdir -p $(dir $@)
	$(X16_CC) -c $(FORTH_CORE_FLAGS) -o $@ $<
$(FORTH_OBJ_DIR)/%.o: forth/src/%.s $(wildcard forth/src/*.inc src/forth/*.inc)
	@mkdir -p $(dir $@)
	$(X16_CC) -c $(FORTH_CORE_FLAGS) -Wa,--defsym,FORTH_IN_LOGO=1 $(FORTH_CORE_SDEFS) -o $@ $<
$(X16_PRG): $(FORTH_OBJS)
X16_SRC    += src/forth/lforth.c src/forth/lforth28.c src/forth/lforth30.c src/forth/lforth31.c src/forth/lforth.s $(FORTH_OBJS)
endif

# One link produces the resident PRG and the banked sections; the banks
# are cut out of the ELF and packed into LOGO.BNK.
$(X16_PRG): $(ALL_DEPS) $(LIB_FILES)
	@mkdir -p $(X16_DIR)
	$(X16_CC) $(X16_CFLAGS) $(X16_LDFLAGS) $(LOGO_FORTH_LDFLAGS) -T $(X16_LD) -o $@ $(X16_SRC)
	@# the linker's .elf side file has been seen to read back as all zeros
	@# later on macOS's exFAT driver; keep a plain copy for the tools
	@cp $@.elf $(X16_DIR)/LOGO.elf
	@for b in $(X16_BANKS); do \
		$(OBJCOPY) -O binary --only-section=.bank$$b $(X16_DIR)/LOGO.elf $(X16_DIR)/bank$$b.bin; done
	@printf 'LOGO.PRG: %s bytes (low RAM limit 38655)\n' "$$(wc -c < $@ | tr -d ' ')"
	@python3 x16-kit/banks/pack_banks.py --id LG $(X16_BNK) 1 $(X16_BNK_IMAGES)
	@# the Logo library goes next to LOGO.PRG (LOGOLIB/NAME.LG)
	@mkdir -p $(X16_DIR)/LOGOLIB && rm -f $(X16_DIR)/LOGOLIB/*.LG   # none left over
	@$(if $(LIB_FILES),cp $(LIB_FILES) $(X16_DIR)/LOGOLIB/)
	@python3 x16-kit/banks/check_banks.py $(OBJDUMP) $(X16_DIR)/LOGO.elf tools/banks_config.py

$(X16_BNK): $(X16_PRG)

$(X16_TEST): $(ALL_DEPS)
	@mkdir -p $(dir $@)
	$(X16_CC) $(X16_CFLAGS) $(X16_LDFLAGS) -DLOGO_SELFTEST -o $@ src/main.c src/selftest.c \
		src/hal/con.c $(wildcard src/hal/x16/*.c src/hal/x16/*.s) $(KIT_SRC)

$(HOST_BIN): $(ALL_DEPS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CFLAGS) -o $@ $(HOST_SRC)

# the library's index: rebuilt when a library file changes (committed,
# since the host build reads lib/ directly)
$(LIB_INDEX): $(LIB_LG) lib/LOGOLIB tools/make_lib_index.py   # the folder: a file removed
	@python3 tools/make_lib_index.py lib/LOGOLIB > $@

# HELP's text and index, from the language reference (docs/reference);
# committed too, as the index is
REF_MD := $(wildcard docs/reference/[0-9][0-9]-*.md)
lib/LOGOLIB/HELP.IDX: lib/LOGOLIB/HELP.TXT
lib/LOGOLIB/HELP.TXT: $(REF_MD) tools/make_help.py
	@python3 tools/make_help.py

# X16 Forth's HELP files, from the Forth reference (docs/forth-reference);
# committed, and copied beside FORTH.PRG by forth/build.sh
FREF_MD := $(wildcard docs/forth-reference/[0-9][0-9]-*.md)
FORTH_HELP := forth/help/FHELP.TXT forth/help/FHELP.IDX
forth/help/FHELP.IDX: forth/help/FHELP.TXT
forth/help/FHELP.TXT: $(FREF_MD) tools/make_help.py
	@python3 tools/make_help.py --forth

# also checks the X16's own float helpers (x16-kit/float) against the
# host's floats
test: $(HOST_BIN) $(LIB_INDEX) $(LIB_HELP) $(FORTH_HELP)
	@tools/run_tests.sh $(HOST_BIN)
	@$(HOST_CC) -O2 -o $(BUILD)/host/test_float x16-kit/float/test_float.c && $(BUILD)/host/test_float
	@python3 tools/check_guide.py
	@X16EMU="$(X16EMU)" python3 tools/check_forth_guide.py
	@python3 tools/make_help.py --check
	@python3 tools/make_help.py --check --forth
	@python3 tools/make_vscode.py --check
	@tools/check_logofmt.sh $(HOST_BIN)

# the three copies of F7's rules format alike: the editor's
# (LOGOLIB/EDIT.F7.LG, run in the host build), tools/logofmt.py and the
# VS Code extension's editors/vscode/logofmt.js (when node is installed)
check-format: $(HOST_BIN)
	@tools/check_logofmt.sh $(HOST_BIN)

# the VS Code grammar and themes (editors/vscode), from prims.def, the
# reference and the library's index
vscode:
	@python3 tools/make_vscode.py

# the README's pictures (assets/screenshots), from the emulator: needs
# python3 with Pillow; about a minute and a half, in the emulator's window
PYTHON ?= python3
screenshots: $(X16_PRG)
	@X16EMU="$(X16EMU)" $(PYTHON) tools/make_screenshots.py

# the beginner's guide (docs/guide), the reference (docs/reference), the
# Forth guide and reference (docs/forth-guide, docs/forth-reference, run in
# x16emu: tools/check_forth_guide.py):
# every example runs without an error and HELP's files are up to date,
# and the guide's pictures and examples/guide files are up to date (--write
# remakes them)
check-guide: $(HOST_BIN) $(LIB_INDEX) $(LIB_HELP) $(FORTH_HELP)
	@python3 tools/check_guide.py
	@X16EMU="$(X16EMU)" python3 tools/check_forth_guide.py
	@python3 tools/make_help.py --check
	@python3 tools/make_help.py --check --forth

# LOGO_GC_STRESS (src/core/heap.c): a handle held across an allocation
# without PROTECT shows up as a wrong result or a "freed node" abort.
# 45 banks: an 11-bank heap (memmap.h: the heap starts at bank 34 since
# code bank 25, 2026-12-26; 10 banks left evalstack.lg's deep recursion
# short of heap, not stack, once the songs' 12 primitive names took
# their nodes: 2026-12-23).
gc-stress: $(HOST_BIN) $(LIB_INDEX)
	@LOGO_GC_STRESS=1 LOGO_BANKS=45 tools/run_tests.sh $(HOST_BIN)

# extra emulator options, e.g. make run RUN_FLAGS="-joy1 -joy2" (game
# controllers as joysticks 1 and 2). For a Switch controller, also set
# SDL_GAMECONTROLLER_USE_BUTTON_LABELS=0 (README, Running in the emulator).
# The emulator's SD card is $(X16_DIR); examples/, demos/ and utils/ are
# copied there so LOAD "examples/duel.lg works as the files' own comments
# say. Files of the same name are replaced; others there are left alone.
RUN_FLAGS ?=
run: $(X16_PRG) $(X16_BNK)
	@for d in examples demos utils; do \
		mkdir -p $(X16_DIR)/$$d && cp -R $$d/. $(X16_DIR)/$$d/; done
	"$(X16EMU)" -fsroot $(X16_DIR) -prg $(X16_PRG) -run -scale 2 $(RUN_FLAGS)

# The cartridge (Step 8e; README "Running from a cartridge"): LOGO.PRG,
# LOGO.BNK and the library in cartridge ROM from bank 32, as LOGO.CRT
# (x16emu -cart) and LOGO.BIN (raw: x16emu -cartbin, or to program a
# real cartridge). src/hal/x16/cart/ has the boot code (bank 32).
X16_CART_BOOT := $(X16_DIR)/CARTBOOT.BIN
# HELP's files stay on the SD card (LOGOLIB/HELP.TXT, HELP.IDX next to
# the cartridge): 54 KB of ROM, and HELP moves about in them with
# SETREADPOS, which the cartridge's own files don't have. A file on the
# drive comes before the cartridge's, so they are found there.
CART_LIB_FILES := $(filter-out $(LIB_HELP),$(LIB_FILES))
cart: $(X16_DIR)/LOGO.CRT
$(X16_DIR)/LOGO.CRT: $(X16_PRG) $(X16_BNK) $(LIB_FILES) src/hal/x16/cart/boot.s \
                     src/hal/x16/cart/cart.ld tools/make_cart.py
	$(X16_CC) -nostdlib -nostartfiles -Wl,-e,0 -T src/hal/x16/cart/cart.ld \
		-o $(X16_CART_BOOT) src/hal/x16/cart/boot.s
	@python3 tools/make_cart.py $(LLVM_MOS)/bin/llvm-nm $(X16_DIR)/LOGO.elf $(X16_CART_BOOT) $(X16_PRG) $(X16_BNK) \
		$(X16_DIR)/LOGO.BIN $@ $(CART_LIB_FILES) $(CART_EXTRA_LIB)

# run the cartridge with no files: a folder of its own as the SD card
run-cart: $(X16_DIR)/LOGO.CRT
	@mkdir -p $(BUILD)/cartfs
	"$(X16EMU)" -fsroot $(BUILD)/cartfs -cart $(X16_DIR)/LOGO.CRT -scale 2 $(RUN_FLAGS)

emu-test: $(X16_TEST)
	@X16EMU="$(X16EMU)" tools/emu_smoke.sh $(X16_TEST)

# Golden tests on the emulator use a separate build that reads TEST.LG.
# The release build is made first: it has code the test build leaves
# out (the line editor, in bank 7), so a bank can be full only there.
emu-logo-test: $(X16_PRG)
	@$(MAKE) --no-print-directory X16_DIR=$(BUILD)/x16test X16_EXTRA=-DLOGO_TEST_FILE \
		$(BUILD)/x16test/LOGO.PRG
	@mkdir -p $(BUILD)/x16test/LOGOLIB && rm -f $(BUILD)/x16test/LOGOLIB/*.LG \
		&& cp $(LIB_FILES) $(TEST_LIB_FILES) $(BUILD)/x16test/LOGOLIB/
	@X16EMU="$(X16EMU)" tools/emu_logo_test.sh $(BUILD)/x16test

# Forth inside Logo (phase 4): the LOGO_FORTH=1 test build, and the
# tests only it can run (tests/logoforth/: FORTH, FORTHDEFINE ...).
# Logo's own tests pass there too, but for the two that list every
# primitive (more.lg, primitives.lg): TESTS="tests/*.lg" runs them.
emu-logoforth-test:
	@$(MAKE) --no-print-directory LOGO_FORTH=1 X16_DIR=$(BUILD)/x16forthtest \
		X16_EXTRA=-DLOGO_TEST_FILE $(BUILD)/x16forthtest/LOGO.PRG
	@mkdir -p $(BUILD)/x16forthtest/LOGOLIB && rm -f $(BUILD)/x16forthtest/LOGOLIB/*.LG \
		&& cp $(LIB_FILES) $(FORTH_LIB_FILES) $(TEST_LIB_FILES) $(BUILD)/x16forthtest/LOGOLIB/
	@TESTS="$${TESTS:-$(wildcard tests/logoforth/*.lg)}" X16EMU="$(X16EMU)" \
		tools/emu_logo_test.sh $(BUILD)/x16forthtest

# The same tests on the cartridge build, with an SD card holding only
# TEST.LG, HELP's files (as they would be beside a cartridge) and what
# the tests write: the library comes from the cartridge.
# TESTS="tests/x.lg ..." picks some. Not dir.lg, which lists
# the SD card's LOGOLIB folder (FILES doesn't list the cartridge), nor
# dirfull.lg, which does too; tests/cart/ holds the tests only the
# cartridge runs (the host and emulator runs take tests/*.lg only), such
# as its own dir.lg.
CART_TESTS := $(filter-out tests/dir.lg tests/dirfull.lg,$(wildcard tests/*.lg)) \
              $(wildcard tests/cart/*.lg)
emu-cart-test:
	@rm -f $(BUILD)/x16test/LOGO.CRT
	@$(MAKE) --no-print-directory X16_DIR=$(BUILD)/x16test X16_EXTRA=-DLOGO_TEST_FILE \
		CART_EXTRA_LIB="$(TEST_LIB_FILES)" $(BUILD)/x16test/LOGO.CRT
	@rm -rf $(BUILD)/x16cartfs && mkdir -p $(BUILD)/x16cartfs/LOGOLIB \
		&& cp $(LIB_HELP) $(BUILD)/x16cartfs/LOGOLIB/
	@X16EMU="$(X16EMU)" EMU_CART=$(BUILD)/x16test/LOGO.CRT EMU_FSROOT=$(BUILD)/x16cartfs \
		TESTS="$${TESTS:-$(CART_TESTS)}" tools/emu_logo_test.sh $(BUILD)/x16test

# x16-kit's own tests: the float helpers on the host; emutest's and the
# banks kit's examples in the emulator, and the bank check refusing a
# broken one
# The Forth prototype (forth/): its test build, and its golden-output
# tests in the emulator
# Long file names (2026-12-31: up to 248 characters) on the ROM's own
# DOS: each test on a fresh copy of x16emu's SD card image, with the
# build's files copied onto it (x16-kit/emutest EMU_SDCARD: mtools, or
# macOS's hdiutil and mount), as x16emu's -fsroot stand-in takes names
# of only 79 characters with "@:" and ",S,W". The three test builds:
# FORTH.PRG's, Logo's and Logo with Forth's; Logo's on a card of only
# LOGO.BNK and LOGOLIB (sd/: the build folder won't fit the image).
X16EMU_SDCARD ?= $(dir $(shell command -v $(X16EMU)))sdcard.img.zip
emu-sdcard-test: $(FORTH_HELP)
	@LLVM_MOS=$(LLVM_MOS) forth/build.sh $(BUILD)/forth -DFORTH_TEST_FILE -Wa,--defsym,FORTH_TEST_STOP=1
	@mkdir -p $(BUILD)/forth/card && cp $(BUILD)/forth/FORTH.PRG $(BUILD)/forth/FORTH.BNK $(BUILD)/forth/card/
	@EMU_SDCARD="$(X16EMU_SDCARD)" X16EMU="$(X16EMU)" x16-kit/emutest/emutest.sh $(BUILD)/forth/card \
		$(BUILD)/forth/card/FORTH.PRG forth/tests/sdcard/*.fs
	@$(MAKE) --no-print-directory X16_DIR=$(BUILD)/x16test X16_EXTRA=-DLOGO_TEST_FILE $(BUILD)/x16test/LOGO.PRG
	@mkdir -p $(BUILD)/x16test/LOGOLIB && rm -f $(BUILD)/x16test/LOGOLIB/*.LG \
		&& cp $(LIB_FILES) $(TEST_LIB_FILES) $(BUILD)/x16test/LOGOLIB/
	@rm -rf $(BUILD)/x16test/sd && mkdir -p $(BUILD)/x16test/sd \
		&& cp -R $(BUILD)/x16test/LOGO.BNK $(BUILD)/x16test/LOGOLIB $(BUILD)/x16test/sd/
	@TESTS="$(wildcard tests/sdcard/*.lg)" EMU_SDCARD="$(X16EMU_SDCARD)" EMU_FSROOT=$(BUILD)/x16test/sd \
		X16EMU="$(X16EMU)" tools/emu_logo_test.sh $(BUILD)/x16test
	@$(MAKE) --no-print-directory LOGO_FORTH=1 X16_DIR=$(BUILD)/x16forthtest \
		X16_EXTRA=-DLOGO_TEST_FILE $(BUILD)/x16forthtest/LOGO.PRG
	@mkdir -p $(BUILD)/x16forthtest/LOGOLIB && rm -f $(BUILD)/x16forthtest/LOGOLIB/*.LG \
		&& cp $(LIB_FILES) $(FORTH_LIB_FILES) $(TEST_LIB_FILES) $(BUILD)/x16forthtest/LOGOLIB/
	@rm -rf $(BUILD)/x16forthtest/sd && mkdir -p $(BUILD)/x16forthtest/sd \
		&& cp -R $(BUILD)/x16forthtest/LOGO.BNK $(BUILD)/x16forthtest/LOGOLIB $(BUILD)/x16forthtest/sd/
	@TESTS="$(wildcard tests/logoforth/sdcard/*.lg)" EMU_SDCARD="$(X16EMU_SDCARD)" \
		EMU_FSROOT=$(BUILD)/x16forthtest/sd X16EMU="$(X16EMU)" tools/emu_logo_test.sh $(BUILD)/x16forthtest

forth-test: $(FORTH_HELP)
	@LLVM_MOS=$(LLVM_MOS) forth/build.sh $(BUILD)/forth -DFORTH_TEST_FILE -Wa,--defsym,FORTH_TEST_STOP=1
	@mkdir -p $(BUILD)/forth/card && cp $(BUILD)/forth/FORTH.PRG $(BUILD)/forth/FORTH.BNK $(BUILD)/forth/card/
	@X16EMU="$(X16EMU)" x16-kit/emutest/emutest.sh $(BUILD)/forth/card $(BUILD)/forth/card/FORTH.PRG \
		forth/tests/*.fs

# Forth from the keyboard in the emulator: builds the ordinary version
# (FORTH.PRG and the FORTH.BNK it loads at start-up) and starts it
# The Forth 2012 test suite on the test build (forth/suite.sh downloads
# it into tmp/; not part of forth-test, as it needs the network)
forth-suite: forth-test
	@X16EMU="$(X16EMU)" forth/suite.sh $(BUILD)/forth

forth-run: $(FORTH_HELP)
	@LLVM_MOS=$(LLVM_MOS) forth/build.sh $(BUILD)/forth-run
	"$(X16EMU)" -fsroot $(BUILD)/forth-run -prg $(BUILD)/forth-run/FORTH.PRG -run -scale 2 $(RUN_FLAGS)

kit-test:
	@mkdir -p $(BUILD)/host $(BUILD)/kit/card
	@$(HOST_CC) -O2 -o $(BUILD)/host/test_float x16-kit/float/test_float.c && $(BUILD)/host/test_float
	@$(X16_CC) -Os -g -o $(BUILD)/kit/card/SUM.PRG x16-kit/emutest/example/sum.c
	@X16EMU="$(X16EMU)" x16-kit/emutest/emutest.sh $(BUILD)/kit/card $(BUILD)/kit/card/SUM.PRG \
		x16-kit/emutest/example/tests/*.in
	@LLVM_MOS=$(LLVM_MOS) x16-kit/banks/example/build.sh $(BUILD)/kit/banks
	@X16EMU="$(X16EMU)" x16-kit/emutest/emutest.sh $(BUILD)/kit/banks $(BUILD)/kit/banks/EXAMPLE.PRG \
		x16-kit/banks/example/tests/*.in
	@# the example with a rule broken on purpose: the check must refuse it
	@if LLVM_MOS=$(LLVM_MOS) x16-kit/banks/example/build.sh $(BUILD)/kit/bad -DBAD \
		> $(BUILD)/kit/bad.txt 2>&1; then echo "check_banks.py missed the broken rule"; exit 1; fi
	@grep -q 'resident code calling a bank' $(BUILD)/kit/bad.txt && echo "check_banks.py refuses the broken example: ok"
	@LLVM_MOS=$(LLVM_MOS) X16EMU="$(X16EMU)" x16-kit/gfx/test.sh $(BUILD)/kit/gfx
	@LLVM_MOS=$(LLVM_MOS) X16EMU="$(X16EMU)" x16-kit/vsync/test.sh $(BUILD)/kit/vsync
	@LLVM_MOS=$(LLVM_MOS) X16EMU="$(X16EMU)" x16-kit/psg/test.sh $(BUILD)/kit/psg
	@LLVM_MOS=$(LLVM_MOS) X16EMU="$(X16EMU)" x16-kit/fm/test.sh $(BUILD)/kit/fm
	@LLVM_MOS=$(LLVM_MOS) X16EMU="$(X16EMU)" x16-kit/song/test.sh $(BUILD)/kit/song
	@LLVM_MOS=$(LLVM_MOS) X16EMU="$(X16EMU)" x16-kit/input/test.sh $(BUILD)/kit/input
	@LLVM_MOS=$(LLVM_MOS) X16EMU="$(X16EMU)" x16-kit/turtle/test.sh $(BUILD)/kit/turtle
	@LLVM_MOS=$(LLVM_MOS) X16EMU="$(X16EMU)" x16-kit/sprite/test.sh $(BUILD)/kit/sprite
	@LLVM_MOS=$(LLVM_MOS) X16EMU="$(X16EMU)" x16-kit/edit/test.sh $(BUILD)/kit/edit
	@LLVM_MOS=$(LLVM_MOS) X16EMU="$(X16EMU)" x16-kit/console/test.sh $(BUILD)/kit/console
	@LLVM_MOS=$(LLVM_MOS) X16EMU="$(X16EMU)" x16-kit/dos/test.sh $(BUILD)/kit/dos

ucb-compare: $(HOST_BIN)
	@UCBLOGO="$(UCBLOGO)" tools/ucb_compare.sh $(HOST_BIN)

size: $(X16_PRG)
	$(LLVM_MOS)/bin/llvm-size -A $(X16_DIR)/LOGO.elf

# what is in each code bank and which banks call which (tools/bank_inventory.py):
# a second link with -g, only to learn each symbol's source file
X16_DEBUG_ELF := $(BUILD)/x16-debug/LOGO.PRG.elf
$(X16_DEBUG_ELF): $(ALL_DEPS)
	@mkdir -p $(dir $@)
	$(X16_CC) $(X16_CFLAGS) -g $(X16_LDFLAGS) -T $(X16_LD) -o $(BUILD)/x16-debug/LOGO.PRG $(X16_SRC)

bank-inventory: $(X16_PRG) $(X16_DEBUG_ELF)
	@python3 tools/bank_inventory.py $(LLVM_MOS)/bin $(X16_DIR)/LOGO.elf $(X16_DEBUG_ELF)

clean:
	rm -rf $(BUILD)
