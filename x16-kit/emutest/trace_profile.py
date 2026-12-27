#!/usr/bin/env python3
"""trace_profile.py SYMS TRACE [--lines INFO LINE | --addrs] > counts.json
(--addrs: resident code counted per instruction address, "name addr")

Reads an x16emu -trace log and counts executed instructions per function
(or per source line with --lines and llvm-dwarfdump's --debug-info and
--debug-line output, of a build with -g),
only between the @@BEGIN@@ and @@END@@ markers the program prints
(emutest.h). SYMS is "addr name section" per line (see emuprofile.sh).
Code in banked RAM (sections named .bankN...) is reported as
bN:function. Part of x16-kit (MIT licence; see README.md). Writes a JSON object; exits
with status 3 (and no output) if the trace has no @@END@@ yet.
"""
import bisect, collections, json, re, sys


def load_syms(path):
    lo, bk = [], collections.defaultdict(list)
    for line in open(path):
        a, n, sec = line.split()
        a = int(a, 16)
        # ".bank12" (or ".bank12.text...") is bank 12, not 1
        b = re.match(r"\.bank(\d+)", sec)
        (bk[int(b.group(1))] if b else lo).append((a, n))
    lo.sort()
    for b in bk:
        bk[b].sort()
    return lo, bk


def load_lines(info_path, line_path, lo, bk):
    """A lookup (bank or None, pc) -> "file.c:line", from llvm-dwarfdump's
    --debug-info and --debug-line output. Every code bank sits at
    $A000-$BFFF, so an address alone is ambiguous (llvm-objdump -l mixes
    banks up): each line-table sequence is one function, and the
    compile unit's subprogram starting at the sequence's address names
    it; the symbol table says which bank has that function there."""
    # compile units: line-table offset -> {low_pc: name}
    subs, cur, stmt, low = {}, {}, None, None
    for line in open(info_path, errors="replace"):
        if "DW_TAG_compile_unit" in line:
            cur, stmt, low = {}, None, None
            continue
        m = re.search(r"DW_AT_stmt_list\s*\((0x[0-9a-f]+)\)", line)
        if m:
            stmt = int(m.group(1), 16)
            subs[stmt] = cur
            continue
        m = re.search(r"DW_AT_low_pc\s*\((0x[0-9a-f]+)\)", line)
        if m:
            low = int(m.group(1), 16)
            continue
        m = re.search(r'DW_AT_name\s*\("([^"]+)"\)', line)
        if m and low is not None:
            cur.setdefault(low, m.group(1))
            low = None
        elif "DW_TAG_" in line:
            low = None
    # functions by (address, name without LTO's .N suffix) -> bank
    where = collections.defaultdict(list)
    for a, n in lo:
        where[(a, re.sub(r"\.\d+$", "", n))].append(None)
    for b, L in bk.items():
        for a, n in L:
            where[(a, re.sub(r"\.\d+$", "", n))].append(b)
    rows = collections.defaultdict(list)   # bank -> [(addr, "file:line")]
    files, table, seq = {}, None, []

    def end_seq():
        if not seq:
            return
        a0 = seq[0][0]
        name = subs.get(table, {}).get(a0)
        banks = where.get((a0, name), []) if name else []
        if a0 < 0xA000:
            bank = None
        elif banks:
            bank = banks[0]
        else:
            seq.clear()
            return   # can't tell which bank: leave it out
        rows[bank].extend(seq)
        seq.clear()

    for line in open(line_path, errors="replace"):
        m = re.match(r"^debug_line\[(0x[0-9a-f]+)\]", line)
        if m:
            end_seq()
            table, files = int(m.group(1), 16), {}
            continue
        m = re.match(r"^file_names\[\s*(\d+)\]:", line)
        if m:
            fi = int(m.group(1))
            continue
        m = re.match(r'^\s+name: "([^"]+)"', line)
        if m:
            files[fi] = m.group(1).split("/")[-1]
            continue
        m = re.match(r"^0x([0-9a-f]+)\s+(\d+)\s+\d+\s+(\d+)", line)
        if m:
            a, ln, f = int(m.group(1), 16), int(m.group(2)), int(m.group(3))
            seq.append((a, f"{files.get(f, '?')}:{ln}"))
            if "end_sequence" in line:
                # the end: code after it has no lines of its own (the C
                # library's, say), so it must not count as this line
                seq[-1] = (a, None)
                end_seq()
    end_seq()
    for b in rows:   # where one sequence ends and the next starts, the start wins
        rows[b].sort(key=lambda r: (r[0], r[1] is not None))
    keys = {b: [a for a, _ in r] for b, r in rows.items()}

    def lookup(bank, pc):
        """the line, or None for code without lines"""
        k = bisect.bisect_right(keys.get(bank, []), pc) - 1
        return rows[bank][k][1] if k >= 0 else None
    return lookup


def main():
    lo, bk = load_syms(sys.argv[1])
    lines = None
    addrs = len(sys.argv) > 3 and sys.argv[3] == "--addrs"
    if len(sys.argv) > 5 and sys.argv[3] == "--lines":
        lines = load_lines(sys.argv[4], sys.argv[5], lo, bk)
    la = [a for a, _ in lo]
    ba = {b: [a for a, _ in L] for b, L in bk.items()}
    cnt = collections.Counter()
    on, ended, tail = False, False, ""
    rec = re.compile(r"\[ *\d+\]")   # "[ 1146400]" or "[10386582]"
    for line in open(sys.argv[2], errors="replace"):
        # echoed program output appears in front of trace lines; ROM
        # source-listing lines (indented) are ignored. The instruction
        # counter loses its leading space past 9,999,999, so match it.
        m = rec.search(line)
        j = m.start() if m else -1
        if j > 0 or (j < 0 and not line.startswith("    ")):
            tail = (tail + (line if j < 0 else line[:j]))[-200:]
            if not on and "BEGIN@@" in tail:
                on, tail = True, ""
            elif on and "END@@" in tail:
                ended = True
                break
        if not on or j < 0:
            continue
        i = line.find(":.,", j)
        if i < 0:
            continue
        pc = int(line[i + 3:i + 7], 16)
        if 0x801 <= pc < 0xA000:
            fn = lo[bisect.bisect_right(la, pc) - 1][1]
            name = (lines(None, pc) or f"{fn} (no lines)") if lines else fn
            if addrs:
                name = f"{name} {pc:04x}"
        elif pc < 0xC000:
            bs = line[i - 2:i]
            b = int(bs, 16) if bs != "--" else -1
            k = bisect.bisect_right(ba.get(b, []), pc) - 1
            fn = bk[b][k][1] if k >= 0 else "?"
            if lines:
                name = f"b{b}:" + (lines(b, pc) or f"{fn} (no lines)")
            else:
                name = f"b{b}:" + fn
        else:
            name = "ROM"
        cnt[name] += 1
    if not ended:
        sys.exit(3)   # trace incomplete (emu_profile.sh polls on this)
    json.dump(cnt, sys.stdout)


if __name__ == "__main__":
    main()
