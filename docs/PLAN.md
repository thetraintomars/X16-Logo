# X16 Logo — Action Plan

An educational implementation of the Logo language for the Commander X16
(65C02 @ 8 MHz, 512 KB–2 MB banked RAM, VERA graphics, VERA PSG + YM2151 audio),
running on real hardware and in the official emulator (`x16emu`).

## 1. Toolchain decision

| Option | Verdict |
|---|---|
| Pure 65C02 assembly | Fastest/smallest, but a full Logo (reader, evaluator, GC, ~200 primitives, editor) is too much to write and debug by hand. |
| cc65 C | Works, good X16 headers, but code is ~2–4× slower and larger than llvm-mos. Code size is critical here. |
| **llvm-mos C (C11) + asm hot paths** ✅ | Real optimizer, LTO, zero-page imaginary registers, `mos-cx16-clang` target. Same C core also builds natively on macOS for fast testing. |

Assembly is reserved for: VERA line drawing, GC mark loop, bank-switch trampolines, IRQ handler.

## 2. Memory architecture

Low RAM is ~38 KB (`$0801–$9EFF`); everything else lives in 8 KB windows at
`$A000–$BFFF` selected by writing the bank number to `$00`.

```
$0000-$00FF  zero page: llvm-mos imaginary registers + VM hot state
$0100-$01FF  6502 hardware stack (256 bytes — no deep C recursion!)
$0801-$9EFF  RESIDENT: crt0, evaluator, node access, GC, trampolines,
             VERA driver, float glue, C soft stack, OVERLAY AREA
$A000-$BFFF  BANKED WINDOW
   bank 0     KERNAL reserved
   banks 1-4  evaluator stack (16,384 16-bit entries)          [as built]
   banks 5-36 node heap: 32 banks → 32,768 handles × 8 bytes   [as built]
   next       code overlay images (copied to the overlay area to run)
   next       flood-fill stack, sound queue, edit buffer
```

As built in Step 2, handles are 15 bits (the top bit marks an immediate
small integer), so the heap tops out at 32,768 nodes = 256 KB. That fits the
512 KB baseline machine with room left for overlays and buffers.

Rules:

- **Nodes are 16-bit handles**, not pointers: `bank = HEAP_BASE + (h >> 10)`,
  `addr = $A000 + (h & $3FF) * 8`. Node = tag byte + two 16-bit fields.
  All heap access goes through a tiny accessor layer.
- **Design for 512 KB, scale up with 2 MB.** Detect RAM size at boot
  (`MEMTOP` reports the bank count) and size heap/strings accordingly.
- **Code overlays** are stored in banked RAM but must be **copied into a
  low-RAM overlay area to run**: code executing from `$A000` cannot switch
  banks to reach the heap without switching itself out. A loader puts
  `LOGO.B01`, `LOGO.B02`, … into their banks at boot; resident trampolines
  copy in the needed overlay (if not already present) and call it.
- **No C recursion for Logo recursion.** Explicit eval stack in banked RAM;
  proper tail calls so recursive spirals run forever.
- **GC**: mark-and-sweep over fixed-size nodes with a free list; mark bits in a
  separate bitmap bank; non-recursive marking.
- Future option: ROM cartridge build (cartridge banks 32–255).

## 3. Language semantics (reference: UCBLogo)

- Data types: words (interned, case-insensitive), numbers, lists, arrays,
  property lists.
- Numbers: tagged small integers for speed; fall back to the ROM math library
  (5-byte floats: FADD, FMULT, SIN, COS, ATN, SQR, FOUT) via `JSRFAR`.
- Dynamic scope; `TO…END`, `MAKE`, `LOCAL`, `THING`, `OUTPUT`, `STOP`, `RUN`,
  `IF`/`IFELSE`, `REPEAT`/`REPCOUNT`, `CATCH`/`THROW`.
- Words/lists: `FIRST BUTFIRST LAST BUTLAST FPUT LPUT SENTENCE LIST WORD ITEM
  COUNT MEMBER? EMPTY? EQUAL?` …
- Higher-level procedures (`MAP`, `FILTER`, `REDUCE`, `FOREACH`, `FOR`) written
  in Logo in `lib/logolib.lg`, loaded from SD.
- Procedure bodies pre-parsed once ("treeify") with cached primitive arity.

## 4. Source layout & HAL

```
x16-logo/
  Makefile                 # targets: x16, host, run, test, clean
  docs/                    # this plan, design notes, user manual
  src/core/                # portable C: node, gc, symbol, number, reader, printer, eval, error
  src/prims/               # primitive groups (each = one overlay bank on X16)
  src/hal/hal.h            # hardware abstraction interface
  src/hal/x16/             # VERA, audio, KERNAL, banking (C + .s)
  src/hal/host/            # macOS: stdio console, turtle drawing → image file
  src/platform/x16/        # X16-specific startup, linker script tweaks
  lib/logolib.lg           # Logo-defined library procedures
  tests/                   # *.lg + *.expected golden tests (run on host build)
  tools/                   # build helpers (SD image packing, test runner)
```

The host build lets the reader/evaluator/GC be tested in milliseconds with a
native debugger and sanitizers; the emulator is only needed for hardware work.

## 5. Graphics (VERA)

- Layer 0: 320×240 @ 8 bpp bitmap (76,800 bytes VRAM). Layer 1: text, transparent
  over the drawing, opaque command strip at bottom (split screen).
  `FULLSCREEN` / `TEXTSCREEN` / `SPLITSCREEN` toggle layer config.
- Lines via the **VERA FX line helper**; software Bresenham fallback for
  `PENREVERSE` (XOR needs read-modify-write).
- **Turtle = hardware sprite**, 32–36 pre-rendered headings in free VRAM
  (`$13000–$1AFFF`). No erase/redraw. Multiple turtles possible later (128 sprites).
- Turtle state in 16.16 fixed point with a sine table.
- `FILL` (scanline flood fill, stack in banked RAM), `LABEL` (ROM charset),
  `WRAP`/`WINDOW`/`FENCE`, `SETPC`/`SETBG` with 256-colour palette.
- Prototype with KERNAL `GRAPH_*` / `FB_*`, then replace.

## 6. Sound

- VERA PSG (16 voices) → `TONE freq duration`, sound effects.
- YM2151 FM (8 voices) → `PLAY [C4 E4 G4]`, `INSTRUMENT n`, using the ROM AUDIO
  bank routines via `JSRFAR`.
- Background sound queue driven by the VSYNC IRQ (60 Hz); `WAIT n` in 1/60 s.

## 7. I/O

- Console in ISO mode (Logo needs `[ ] " : \ |` and lowercase).
- `SAVE`/`LOAD`/`EDIT` via KERNAL file I/O → CMDR-DOS (SD card / host fs in emulator).
- Full-screen `EDIT` in 80×60 text mode, buffer in banked RAM.
- Later: `MOUSEPOS`, `BUTTON?`, joystick.

## 8. Milestones

- [x] **Step 1 — Toolchain & smoke test.** Install llvm-mos-sdk; `make` builds
      `LOGO.PRG`; boots in `x16emu`; proves banked RAM read/write, RAM size
      detection, VERA 320×240×8 bitmap, a sprite, and a PSG beep. Host build of
      the same tree compiles and runs.
- [x] **Step 2 — Core on host.** Node heap, GC, symbols, reader, printer, evaluator
      with `PRINT MAKE TO/END IF REPEAT OUTPUT STOP` + arithmetic. Golden tests.
      *Result:* passes on host; the X16 build is ~9 KB too big for low RAM
      even at `-Oz -flto` (arith/number ≈ 13 KB because of int32/float code).
- [ ] **Step 3 — Core on X16.** Resident/overlay split with a low-RAM overlay
      area, bank loader, size reductions (shared 32-bit helpers, buffers in
      golden RAM `$0400–$07FF`), REPL running in the emulator, GC stress test.
- [ ] **Step 4 — Turtle.** `FD BK LT RT PU PD HOME CS SETXY SETH SETPC`,
      sprite turtle, split screen.
- [ ] **Step 5 — Words, lists, arrays, plists** + `lib/logolib.lg`.
- [ ] **Step 6 — Sound.** PSG `TONE`, FM `PLAY`, background queue.
- [ ] **Step 7 — Editor, SAVE/LOAD, friendly error messages.**
- [ ] **Step 8 — Extras.** `FILL`, `LABEL`, multiple turtles, mouse/joystick,
      ROM cartridge build.

## 9. Development environment

- llvm-mos-sdk (macOS arm64 release) installed outside the repo; path set via
  `LLVM_MOS` in the Makefile (override with `make LLVM_MOS=/path/to/llvm-mos`).
- Emulator: `x16emu` r49+; path set via `X16EMU`.
- `make run` → `x16emu -prg build/x16/LOGO.PRG -run -scale 2`.
- `make test` → host build + golden tests.
