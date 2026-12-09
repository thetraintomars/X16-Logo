# src/core

The interpreter core, portable C (hardware only through `hal/hal.h`):

- `heap.c`, `heapraw.h` — 8-byte nodes in banked RAM, 16-bit handles,
  mark-and-sweep GC
- `word.c` — interned, case-insensitive words and their bindings
- `number.c` — fixnums, 32-bit integers, floats
- `reader.c`, `parse.c` — text to tokens to call trees (bank 1)
- `eval.c`, `stack.c` — the evaluator and its stack in banked RAM
- `unwind.c` (code bank 6) — CATCH, THROW, unwinding after errors
- `printer.c`, `error.c`, `repl.c` — output, UCBLogo-style errors, the REPL
- `bank.h`, `far.c`, `memmap.h`, `init.c` — banked code and memory layout
- `raw_x16.s` — hand-written 65C02 heap/stack accessors (X16 build only;
  the host build uses the C versions in `heapraw.h` and `stack.h`)

See [docs/PLAN.md](../../docs/PLAN.md) §2–3 for the design.
