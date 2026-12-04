# X16 Logo — build for the Commander X16 (llvm-mos) and for the host (native cc).
#
#   make            build both targets
#   make x16        build/x16/LOGO.PRG and SELFTEST.PRG
#   make host       build/host/logo  (./logo --selftest for the smoke test)
#   make test       host build + tests/
#   make run        launch LOGO.PRG in x16emu
#   make emu-test   run SELFTEST.PRG in x16emu unattended and check its output
#
# Per-machine paths (LLVM_MOS, X16EMU) belong in config.local.mk (git-ignored);
# see config.local.mk.example.

-include config.local.mk

LLVM_MOS ?= $(HOME)/opt/llvm-mos
X16EMU   ?= x16emu
HOST_CC  ?= cc

X16_CC   := $(LLVM_MOS)/bin/mos-cx16-clang

BUILD    := build
X16_PRG  := $(BUILD)/x16/LOGO.PRG
X16_TEST := $(BUILD)/x16/SELFTEST.PRG
HOST_BIN := $(BUILD)/host/logo

COMMON_SRC := $(wildcard src/*.c src/core/*.c src/prims/*.c src/hal/*.c)
X16_SRC    := $(COMMON_SRC) $(wildcard src/hal/x16/*.c src/hal/x16/*.s)
HOST_SRC   := $(COMMON_SRC) $(wildcard src/hal/host/*.c)
ALL_DEPS   := $(shell find src -type f) Makefile

WARN        := -Wall -Wextra
X16_CFLAGS  := -std=c23 $(WARN) -Isrc -DHAL_X16 -Os -flto
HOST_CFLAGS := -std=c2x $(WARN) -Isrc -DHAL_HOST -O1 -g \
               -fsanitize=address,undefined -fno-omit-frame-pointer

.PHONY: all x16 host test run emu-test size clean

all: x16 host

x16: $(X16_PRG) $(X16_TEST)
host: $(HOST_BIN)

$(X16_PRG): $(ALL_DEPS)
	@mkdir -p $(dir $@)
	$(X16_CC) $(X16_CFLAGS) -o $@ $(X16_SRC)
	@printf 'LOGO.PRG: %s bytes (low RAM limit ~38,655)\n' "$$(wc -c < $@ | tr -d ' ')"

$(X16_TEST): $(ALL_DEPS)
	@mkdir -p $(dir $@)
	$(X16_CC) $(X16_CFLAGS) -DLOGO_SELFTEST -o $@ src/main.c src/selftest.c \
		src/hal/con.c $(wildcard src/hal/x16/*.c src/hal/x16/*.s)

$(HOST_BIN): $(ALL_DEPS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CFLAGS) -o $@ $(HOST_SRC)

test: $(HOST_BIN)
	@tools/run_tests.sh $(HOST_BIN)

run: $(X16_PRG)
	"$(X16EMU)" -prg $(X16_PRG) -run -scale 2

emu-test: $(X16_TEST)
	@X16EMU="$(X16EMU)" tools/emu_smoke.sh $(X16_TEST)

size: $(X16_PRG)
	$(LLVM_MOS)/bin/llvm-size $(X16_PRG).elf

clean:
	rm -rf $(BUILD)
