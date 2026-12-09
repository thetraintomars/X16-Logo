#!/usr/bin/env python3
"""trace_profile.py SYMS TRACE [--lines DISASM] > counts.json

Reads an x16emu -trace log and counts executed instructions per function
(or per source line with --lines and a `llvm-objdump -d -l` listing),
only between the @@BEGIN@@ and @@END@@ markers that the LOGO_TEST_FILE
build prints. SYMS is "addr name section" per line (see emu_profile.sh).
Banked code is reported as bN:function. Writes a JSON object; exits
with status 3 (and no output) if the trace has no @@END@@ yet.
"""
import bisect, collections, json, re, sys


def load_syms(path):
    lo, bk = [], collections.defaultdict(list)
    for line in open(path):
        a, n, sec = line.split()
        a = int(a, 16)
        (bk[int(sec[5])] if sec.startswith(".bank") else lo).append((a, n))
    lo.sort()
    for b in bk:
        bk[b].sort()
    return lo, bk


def load_lines(path):
    m, cur = {}, None
    for line in open(path):
        h = re.match(r"^; (.+):(\d+)$", line.rstrip())
        if h:
            cur = h.group(1).split("/")[-1] + ":" + h.group(2)
            continue
        a = re.match(r"^\s+([0-9a-f]+):", line)
        if a and cur:
            m[int(a.group(1), 16)] = cur
    return m


def main():
    lo, bk = load_syms(sys.argv[1])
    lines = load_lines(sys.argv[4]) if len(sys.argv) > 4 and sys.argv[3] == "--lines" else None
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
            name = lines.get(pc, "?") if lines else lo[bisect.bisect_right(la, pc) - 1][1]
        elif pc < 0xC000:
            bs = line[i - 2:i]
            b = int(bs, 16) if bs != "--" else -1
            k = bisect.bisect_right(ba.get(b, []), pc) - 1
            name = f"b{b}:" + (bk[b][k][1] if k >= 0 else "?")
        else:
            name = "ROM"
        cnt[name] += 1
    if not ended:
        sys.exit(3)   # trace incomplete (emu_profile.sh polls on this)
    json.dump(cnt, sys.stdout)


if __name__ == "__main__":
    main()
