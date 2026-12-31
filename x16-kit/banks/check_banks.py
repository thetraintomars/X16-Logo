#!/usr/bin/env python3
"""check_banks.py OBJDUMP PROGRAM.elf [SETTINGS.py]

Part of x16-kit (MIT licence; see README.md). Checks banks.h's rules on
a linked llvm-mos program whose banked code is in sections named
.bankN (llvm-objdump is OBJDUMP):
  - resident code calls into $A000-$BFFF only from the FAR wrappers
    named in ALLOWED (rule 2),
  - code in bank N only calls addresses of bank N's own code (rule 3),
  - banked code never writes the RAM bank register, $00 (rule 4), and
  - banked code only reads and writes data of its own bank in
    $A000-$BFFF (rule 4: link-time optimisation can merge two banks'
    equal constant tables into one, which the other bank then reads as
    its own bytes).
It also reports the room left for the C soft stack, which grows down
from STACK_TOP towards the end of resident RAM, and fails below
STACK_MIN bytes: resident code and variables growing take it away
without any other warning.

SETTINGS.py is a Python file that may set:
  ALLOWED        names of the resident functions that may call banks
  STACK_TOP      where the soft stack starts (default 0x9F00, as
                 llvm-mos's cx16 linker script)
  STACK_MIN      the least room for it (default 512)
  AVOIDED        {"function": "what to use instead"}: fail if any of
                 these is linked (large library routines, say)
  PAST_END_OK    banks (".bankN") whose code may use memory past the
                 bank's linked end, where the program keeps data
  DATA_FIRST     banks that start with data before their first
                 function: bytes there are not checked as code, and the
                 bank's reads of $A000-$BFFF are not checked
  PAGE_SAFE      names of resident variables that must not cross a
                 256-byte page (indexed tables, where crossing costs a
                 cycle)
  TRAMPOLINE     the shared trampoline's name (default "far_tramp",
                 far_tramp.s): each FAR_STUB is a function that starts
                 with a jsr to it, then the target's bank and address-1;
                 the target must be a function of that bank. A stub is
                 resident, or in a bank (a call from that bank to another
                 that costs no resident RAM: far_tramp reads the stub's
                 bytes before it maps the other bank); rule 3 already
                 keeps other banks from calling a banked one
Prints each problem and exits 1, or prints "bank check: ok".
"""
import re
import runpy
import subprocess
import sys

CALL = re.compile(r"^\s*([0-9a-f]+):.*\t(jsr|jmp)\s+\$([0-9a-f]{4})")
# any call, whatever its address's width (the trampoline may sit below $1000)
ANYCALL = re.compile(r"^\s*([0-9a-f]+):.*\t(jsr|jmp)\s+\$([0-9a-f]+)\b")
# a store to $00 (the RAM bank register) from banked code would unmap
# the running code
# (not an indexed store such as sta $0,x, which writes zero page at X)
BANKWRITE = re.compile(r"^\s*([0-9a-f]+):.*\t(sta|stx|sty|stz|inc|dec)\s+\$0\b(?!x|,)")
HDR = re.compile(r"^\s*\d+\s+(\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s")
FUNC = re.compile(r"^([0-9a-f]+) <(.+)>:$")
SECTION = re.compile(r"^Disassembly of section (\S+):")
# an absolute data operand (not an immediate, not a jump)
DATA = re.compile(r"^\s*([0-9a-f]+):.*\t(lda|sta|ldx|ldy|stx|sty|stz|adc|sbc|and|ora|eor|cmp|cpx|cpy|bit|inc|dec|asl|lsr|rol|ror|tsb|trb)\s+\$([0-9a-f]{4})\b")
# objdump -t: address, flags, section, size, name
SYM = re.compile(r"^([0-9a-f]{8})\s.{7}\s(\S+)\s+([0-9a-f]{8})\s+(\S+)$")


def main():
    if len(sys.argv) not in (3, 4):
        sys.exit(__doc__.split("\n")[0])
    objdump, elf = sys.argv[1], sys.argv[2]
    cfg = runpy.run_path(sys.argv[3]) if len(sys.argv) == 4 else {}
    allowed = set(cfg.get("ALLOWED", ()))
    stack_top = cfg.get("STACK_TOP", 0x9F00)
    stack_min = cfg.get("STACK_MIN", 512)
    avoided = cfg.get("AVOIDED", {})
    past_end_ok = set(cfg.get("PAST_END_OK", ()))
    data_first = set(cfg.get("DATA_FIRST", ()))
    page_safe = set(cfg.get("PAGE_SAFE", ()))
    trampoline = cfg.get("TRAMPOLINE", "far_tramp")

    def dump(*args):
        return subprocess.run([objdump, *args, elf], capture_output=True, text=True,
                              check=True).stdout
    out = dump("-d", "--no-show-raw-insn")
    hdr = dump("-h")
    syms = dump("-t")

    # Every bank's code sits at $A000-$BFFF, so an address alone can't
    # say which bank it is in (objdump even names such addresses after
    # the first bank's symbols). What can be checked: a jsr lands on a
    # function start of the caller's own bank, and any jsr or jmp lands
    # inside the caller's bank's code (below $A000 + its size). A call to
    # another bank whose address happens to match passes.
    bank_end = {}
    for line in hdr.splitlines():
        m = HDR.match(line)
        if m and m.group(1).startswith(".bank"):
            bank_end[m.group(1)] = int(m.group(3), 16) + int(m.group(2), 16)

    # first pass: where each bank's functions start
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

    # each bank's data: [start, end) of its symbols (objects, functions;
    # an assembler label has no size: it holds up to the bank's next one)
    found = {}
    for line in syms.splitlines():
        m = SYM.match(line)
        if m and m.group(2).startswith(".bank"):
            found.setdefault(m.group(2), []).append((int(m.group(1), 16), int(m.group(3), 16)))
    owned = {}
    for sec, lst in found.items():
        lst.sort()
        for i, (start, size) in enumerate(lst):
            if size == 0:
                nxt = next((s for s, _ in lst[i + 1:] if s > start), bank_end.get(sec, start))
                size = nxt - start
            owned.setdefault(sec, []).append((start, start + size))

    def owner_elsewhere(section, target):
        """another bank whose symbol holds target, if this one has none"""
        if any(a <= target < b for a, b in owned.get(section, [])):
            return None
        for other, spans in owned.items():
            if other != section and any(a <= target < b for a, b in spans):
                return other
        return None

    tramp = None
    for line in syms.splitlines():
        m = SYM.match(line)
        if m and m.group(4) == trampoline and not m.group(2).startswith(".bank"):
            tramp = int(m.group(1), 16)
    stubs = []   # (name, address) of each FAR_STUB

    problems = []
    section = func = None
    func_at = None
    stub = False
    for line in out.splitlines():
        m = SECTION.match(line)
        if m:
            section = m.group(1)
            func = None
            continue
        m = FUNC.match(line)
        if m:
            func, func_at = m.group(2), int(m.group(1), 16)
            stub = False
            continue
        banked = section is not None and section.startswith(".bank")
        # a stub's bytes after its jsr are data (bank, address), not code
        if stub:
            continue
        m = ANYCALL.match(line)
        if m and tramp is not None and int(m.group(3), 16) == tramp:
            where = int(m.group(1), 16)
            if m.group(2) != "jsr" or where != func_at:
                problems.append(f"{section} {func}: {m.group(2)} {trampoline} not at the start of "
                                "a stub")
            else:
                stubs.append((func, where, section if banked else None))
                stub = True
            continue
        # data before a DATA_FIRST bank's first function isn't code
        if section in data_first and func in (None, section):
            continue
        if banked and BANKWRITE.match(line):
            problems.append(f"{section} {func}: writes the bank register ($00): {line.strip()}")
            continue
        m = DATA.match(line)
        if m and banked and section not in data_first:
            target = int(m.group(3), 16)
            if 0xA000 <= target < 0xC000:
                other = owner_elsewhere(section, target)
                if target >= bank_end.get(section, 0xA000) and section not in past_end_ok:
                    problems.append(f"{section} {func}: {m.group(2)} ${target:04x} (past the end of {section}'s data)")
                elif other:
                    problems.append(f"{section} {func}: {m.group(2)} ${target:04x} (data of {other}, not {section})")
            continue
        m = CALL.match(line)
        if not m or section is None:
            continue
        target = int(m.group(3), 16)
        if not 0xA000 <= target < 0xC000:
            continue
        if banked:
            # jumps inside a function (to its own labels) are fine as long
            # as they land in this bank's code
            if target not in bank_funcs.get(section, set()) and m.group(2) == "jsr":
                problems.append(f"{section} {func}: jsr ${target:04x} (not in {section})")
            elif target >= bank_end.get(section, 0xA000):
                problems.append(f"{section} {func}: {m.group(2)} ${target:04x} (past the end of {section})")
        elif func not in allowed:
            problems.append(f"{section} {func}: {m.group(2)} ${target:04x} (resident code calling a bank: "
                            "not a FAR wrapper named in ALLOWED)")

    # each stub's bank and target, from its bytes
    if stubs:
        raw = {}   # (None for resident RAM, or the bank's section, address): byte
        rsec = False   # (False: a section not read)
        resident = set()   # loaded sections in resident RAM (not debug info)
        for line in hdr.splitlines():
            m = HDR.match(line)
            if m and 0x0800 <= int(m.group(3), 16) < 0xA000:
                resident.add(m.group(1))
        stub_banks = {sec for _, _, sec in stubs if sec}   # (each bank is at $A000)
        for line in dump("-s").splitlines():
            if line.startswith("Contents of section "):
                name = line[len("Contents of section "):].rstrip(":")
                rsec = (None if name in resident else name if name in stub_banks else False)
                continue
            if rsec is False:
                continue
            parts = line.split()
            if len(parts) < 2:
                continue
            try:
                at = int(parts[0], 16)
            except ValueError:
                continue
            for word in parts[1:5]:
                if not re.fullmatch(r"[0-9a-f]{2,8}", word):
                    break
                for i in range(0, len(word), 2):
                    raw[(rsec, at)] = int(word[i:i + 2], 16)
                    at += 1
        for name, at, sec0 in stubs:
            try:
                bank = raw[(sec0, at + 3)]
                target = raw[(sec0, at + 4)] + 256 * raw[(sec0, at + 5)] + 1
            except KeyError:
                problems.append(f"{name}: can't read the stub's bytes")
                continue
            sec = f".bank{bank}"
            if target not in bank_funcs.get(sec, set()):
                problems.append(f"{name}: stub for ${target:04x} in {sec}, which has no "
                                "function there")
        print(f"FAR stubs: {len(stubs)}")

    for name in sorted(avoided):
        if re.search(r"<" + re.escape(name) + r">:", out):
            problems.append(f"{name} is linked: use {avoided[name]}")

    # the end of resident RAM: the highest section end below the window
    end = 0
    for line in hdr.splitlines():
        m = HDR.match(line)
        if m and not m.group(1).startswith(".zp"):
            size, vma = int(m.group(2), 16), int(m.group(3), 16)
            if 0x0800 <= vma < 0xA000:
                end = max(end, vma + size)
    room = stack_top - end
    print(f"C stack: {room} bytes (resident RAM ends at ${end:04x})")
    for line in syms.splitlines():
        m = SYM.match(line)
        if m and line.split()[-1] in page_safe:
            a, n = int(m.group(1), 16), int(m.group(3), 16)
            if (a & 0xFF) + n > 0x100:
                problems.append(f"{line.split()[-1]} (${a:04x}, {n} bytes) crosses a page: move it")
    if room < stack_min:
        problems.append(f"C stack room {room} < {stack_min} bytes")

    for p in problems:
        print(p)
    if problems:
        sys.exit(1)
    print("bank check: ok")


if __name__ == "__main__":
    main()
