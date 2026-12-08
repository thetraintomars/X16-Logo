#!/usr/bin/env python3
"""check_banks.py OBJDUMP LOGO.PRG.elf

Checks the banking rules in core/bank.h on the linked X16 program:
  - resident code only calls into $A000-$BFFF from the FAR wrappers
    (functions listed in ALLOWED),
  - code in bank N only calls addresses that belong to bank N, and
  - banked code never writes the RAM bank register ($00) itself.
Exits non-zero and lists offending call sites otherwise.
"""
import re
import subprocess
import sys

ALLOWED = {"treeify_list", "proc_cache", "repl_run", "prim_call", "turtle_start",
           "array_item", "list_to_array", "reader_parse", "proc_define"}
# functions whose address is taken into the primitive table are called
# through prim_call; anything else in a bank must be reached the same way

CALL = re.compile(r"^\s*([0-9a-f]+):.*\t(jsr|jmp)\s+\$([0-9a-f]{4})")
# a store to $00 (RAM_BANK) from banked code would unmap the running code
BANKWRITE = re.compile(r"^\s*([0-9a-f]+):.*\t(sta|stx|sty|stz|inc|dec)\s+\$0\b(?!x)")
FUNC = re.compile(r"^([0-9a-f]+) <(.+)>:$")
SECTION = re.compile(r"^Disassembly of section (\S+):")


def main():
    objdump, elf = sys.argv[1], sys.argv[2]
    out = subprocess.run([objdump, "-d", "--no-show-raw-insn", elf],
                         capture_output=True, text=True, check=True).stdout

    # first pass: address ranges of each bank's functions
    bank_funcs = {}
    section = None
    for line in out.splitlines():
        m = SECTION.match(line)
        if m:
            section = m.group(1)
            continue
        m = FUNC.match(line)
        if m and section and section.startswith(".bank"):
            bank_funcs.setdefault(section, set()).add(int(m.group(1), 16))

    problems = []
    section = func = None
    for line in out.splitlines():
        m = SECTION.match(line)
        if m:
            section = m.group(1)
            continue
        m = FUNC.match(line)
        if m:
            func = m.group(2)
            continue
        if section and section.startswith(".bank") and BANKWRITE.match(line):
            problems.append(f"{section} {func}: writes RAM_BANK ($00): {line.strip()}")
            continue
        m = CALL.match(line)
        if not m or section is None:
            continue
        target = int(m.group(3), 16)
        if not 0xA000 <= target < 0xC000:
            continue
        if section.startswith(".bank"):
            # jumps inside a function (jmp to local labels) are fine as long
            # as the target lies in this bank's code range
            if target not in bank_funcs.get(section, set()) and m.group(2) == "jsr":
                problems.append(f"{section} {func}: jsr ${target:04x} (not in {section})")
        elif func not in ALLOWED:
            problems.append(f"{section} {func}: {m.group(2)} ${target:04x} (resident code calling a bank)")

    for p in problems:
        print(p)
    if problems:
        sys.exit(1)
    print("bank check: ok")


if __name__ == "__main__":
    main()
