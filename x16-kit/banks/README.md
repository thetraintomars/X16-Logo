# banks: running C code from banked RAM on the X16, with llvm-mos

The Commander X16 has 38 KB of ordinary RAM for a program, and up to
2 MB of banked RAM: 256 banks of 8 KB, one at a time at $A000-$BFFF.
Code can run there, so a large program can keep most of its code in
banks. This kit has what that takes with llvm-mos:

| File | What it does |
|---|---|
| `banks.h` | The rules, and the macros for calling into a bank: `FAR`, `FARV`, `FAR_WRAPPER`, `BANKED_ENTRY`, and `BSTR` for strings kept in a bank |
| `bankload.h` | Loads the banks from a file at start-up, and checks that each one is right |
| `pack_banks.py` | Packs the banks, cut out of the linked program with `llvm-objcopy`, into that file, each with a signature |
| `check_banks.py` | Reads the linked program and finds calls that break the rules, before they crash on the machine |
| `example/` | A program with two code banks, its linker script, build script and test |

## How it fits together

1. **The linker script** gives each bank a section, `.bank1`, `.bank2`
   and so on, all linked to run at $A000 (`example/example.ld`).
2. **A source file** goes into a bank with one line at its top:

   ```c
   #pragma clang section text = ".bank1.text" rodata = ".bank1.rodata"
   ```

   Its functions and named constants go to bank 1. Its variables stay
   in ordinary RAM.
3. **The build** cuts each bank out of the linked program with
   `llvm-objcopy`, and `pack_banks.py` joins them into one file. Each
   bank is padded to 8 KB and ends with a 4-byte signature: two
   letters of your choosing, the bank's number, and $5A.
4. **The program** calls `bank_load("BANKS.BNK", 8, 1, 2, "EX")` at
   start-up, which loads banks 1 and 2 and checks their signatures. It
   returns false if the file is missing or isn't this program's, for
   example after you rebuilt the program but copied only the PRG.
5. **Resident code calls a banked function through a wrapper:**

   ```c
   FAR_WRAPPER uint32_t square(uint16_t x)
   {
       return FAR(BANK_MATHS, square_in_bank(x));
   }
   ```

   `FAR` maps the bank in, calls, and maps the caller's bank back, so
   banked code can call the wrapper too, from any bank. Mark the banked
   function `BANKED_ENTRY`.
6. **`check_banks.py`** runs after the link and fails the build if any
   rule is broken.

## The rules

`banks.h` explains each one. In short:

1. Banked code may call resident code directly.
2. Resident code calls into a bank only through a FAR wrapper.
3. Code in one bank calls another bank only through a FAR wrapper.
4. Banked code never writes the bank register ($00), which would
   unmap the code that's running, and only uses $A000-$BFFF data of
   its own bank.
5. Resident code that maps a bank to reach data puts the previous
   bank back before returning.
6. A function pointer given to resident code that may switch banks
   points to resident code.

The checker catches 1 to 4 on the linked program. It can't follow
calls through function pointers (rule 6), and a call into another
bank that happens to land on a function start of the caller's own
bank looks right to it.

It also checks two mistakes that are easy to miss:

- **Data merged across banks.** Link-time optimisation can merge two
  banks' identical constant tables into one, so one bank reads the
  other's bytes. The checker finds banked code reading $A000-$BFFF
  data that belongs to another bank.
- **The C stack running short.** llvm-mos's C stack grows down from
  $9F00 towards the end of the program's resident code and variables.
  As those grow, the stack's room shrinks without any warning, until
  deep calls overwrite variables. The checker prints the room and
  fails below a minimum.

## The example

`example/` has resident code (`main.c`, `far.c`), bank 1 (`maths.c`:
squares, and a sum that calls bank 2) and bank 2 (`words.c`: prints a
number in words, from a table kept in the bank). Build and check it:

```sh
example/build.sh build
```

```text
  bank 1:   103 / 8188 bytes
  bank 2:   331 / 8188 bytes
C stack: 32932 bytes (resident RAM ends at $1e5c)
bank check: ok
```

Run it with the emulator (`build/` is the SD card), or test it with
[emutest](../emutest/README.md):

```sh
../emutest/emutest.sh build build/EXAMPLE.PRG example/tests/*.in
```

`example/build.sh build -DBAD` builds it with a resident function that
calls bank 1 directly, and the checker refuses it:

```text
.text bad: jmp $a000 (resident code calling a bank: not a FAR wrapper named in ALLOWED)
```

## Settings

**`pack_banks.py [--id XY] OUT.BNK FIRST bank1.bin ...`**: `XY` is the
signature's two letters (default `BK`), `FIRST` the first bank's number.

**`check_banks.py OBJDUMP PROGRAM.elf [SETTINGS.py]`**: SETTINGS is a
short Python file (`example/banks_config.py`):

| Setting | Meaning |
|---|---|
| `ALLOWED` | the FAR wrappers: the only resident functions that may call into a bank |
| `STACK_TOP`, `STACK_MIN` | where the C stack starts (default $9F00) and the least room it may have (default 512) |
| `AVOIDED` | library routines that must not be linked, each with what to use instead |
| `PAST_END_OK` | banks whose code may use memory past the bank's end, where the program keeps data |
| `DATA_FIRST` | banks that start with data, not code |
| `PAGE_SAFE` | variables that must not cross a 256-byte page |

**`banks.h`**: define `BANK_GET()` and `BANK_SET(b)` before including
it if your program switches banks through functions of its own.
Compiled for anything but the 6502, `FAR` just makes the call and
`BSTR` is the plain string, so the same code can be tested natively.

**`bankload.h`**: the functions are in the header, so with constant
arguments the compiler builds the name and signature into the code.
Include it in one resident file. `bank_read` and `bank_check` are its
two halves, for a program that sometimes has its banks in place
already (from a cartridge's ROM, say).

## Origin and licence

From [X16 Logo](../../README.md), which runs 25 code banks this way
and has the checker run after every build. MIT licence (see
`../LICENSE`).
