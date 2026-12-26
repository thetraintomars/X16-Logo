#!/usr/bin/env python3
"""bank_inventory.py LLVM_BIN LOGO.elf LOGO_g.elf [--md]

What is in each code bank, and which banks call which: the measurements
for grouping code into modules (docs/NEXT.md, 2026-12-26 roadmap).

  LOGO.elf    the real X16 build (sizes and calls come from it)
  LOGO_g.elf  the same sources built with -g (only to learn which source
              file each symbol came from; with -flto the real build has
              no file names). `make bank-inventory` builds it.

Reports:
  1. per bank: bytes used, and bytes per source file;
  2. per source file: the banks (and resident sections) it occupies;
  3. resident RAM per source file (.text .rodata .data .bss ...);
  4. calls between banks: a FAR wrapper (resident) that stores bank T to
     $00 and then calls into $A000-$BFFF enters bank T; every banked
     function that calls that wrapper gives an edge caller-bank -> T.
     Calls made through function pointers (prim_call and the primitive
     table) are not seen; the primitive table says those banks.
"""
import collections
import os
import re
import subprocess
import sys

BANKSIZE = 0x2000
SYM = re.compile(r"^([0-9a-f]{8})\s.{7}\s(\S+)\s+([0-9a-f]{8})\s+(\S+)$")
FUNC = re.compile(r"^([0-9a-f]+) <(.+)>:$")
SECTION = re.compile(r"^Disassembly of section (\S+):")
LOADIMM = re.compile(r"^\s*[0-9a-f]+:\s+ld([axy])\s+#\$([0-9a-f]+)")
STOREBANK = re.compile(r"^\s*[0-9a-f]+:\s+st([axy])\s+\$0\b(?!x)")
CALL = re.compile(r"^\s*[0-9a-f]+:\s+(jsr|jmp)\s+\$([0-9a-f]{4})")
BANKSEC = re.compile(r"^\.bank(\d+)$")
LIBC = {"memmove", "memcmp", "memcpy", "memset", "strlen", "strcmp",
        "strchr", "strcpy", "abort", "exit", "_start"}


def run(*cmd):
    return subprocess.run(cmd, capture_output=True, text=True,
                          check=True).stdout


def rel(path, root):
    return os.path.relpath(path, root) if path.startswith(root) else path


def file_map(dwarfdump, elf_g, root):
    """symbol name -> {source files}, from the -g build's DWARF: only
    definitions with an address (a function with code, a variable with a
    location), each under the file it is declared in; assembly files
    (no subprogram entries) give their unit's name to its labels."""
    names = collections.defaultdict(set)
    cu = None

    def flush(tag, attrs):
        nonlocal cu
        if tag == "compile_unit":
            cu = rel(attrs.get("name", ""), root)
        elif tag in ("subprogram", "variable", "label") and "name" in attrs:
            if tag == "subprogram" and "low_pc" not in attrs:
                return
            if tag == "variable" and "location" not in attrs:
                return
            f = attrs.get("decl_file", cu)
            names[attrs["name"]].add(rel(f, root) if f else cu)

    tag, attrs = None, {}
    for line in run(dwarfdump, "--debug-info", elf_g).splitlines():
        m = re.search(r"DW_TAG_(\w+)", line)
        if m:
            flush(tag, attrs)
            tag, attrs = m.group(1), {}
            continue
        m = re.search(r'DW_AT_(\w+)\s+\((?:"(.*)")?', line)
        if m:
            attrs[m.group(1)] = m.group(2) or True
    flush(tag, attrs)
    return names


def pragma_banks(root):
    """source file -> {bank numbers} from its #pragma clang section."""
    banks = collections.defaultdict(set)
    for d, _, fs in os.walk(os.path.join(root, "src")):
        for f in fs:
            if f.endswith((".c", ".h", ".inc")):
                p = os.path.join(d, f)
                with open(p, errors="replace") as fh:
                    for m in re.finditer(r'section\s+text\s*=\s*"\.bank(\d+)',
                                         fh.read()):
                        banks[rel(p, root)].add(int(m.group(1)))
    return banks


def owner(name, sec, names, pbanks):
    for key in (name, name.split(".")[0]):
        files = names.get(key)
        if not files:
            continue
        if len(files) > 1:
            m = BANKSEC.match(sec)
            want = int(m.group(1)) if m else None
            if want is not None:
                pick = {f for f in files if want in pbanks.get(f, ())}
            else:
                pick = {f for f in files if not pbanks.get(f)}
            if len(pick) == 1:
                files = pick
        return next(iter(files)) if len(files) == 1 else \
            "(several: " + ", ".join(sorted(files)) + ")"
    if not BANKSEC.match(sec) and (name.startswith("__") or name in LIBC):
        return "(llvm-mos runtime library)"
    return "(unknown)"


def main():
    llvm, elf, elf_g = sys.argv[1:4]
    md = "--md" in sys.argv
    objdump = os.path.join(llvm, "llvm-objdump")
    root = os.getcwd()
    names = file_map(os.path.join(llvm, "llvm-dwarfdump"), elf_g, root)
    pbanks = pragma_banks(root)

    # section sizes
    secsize = {}
    for line in run(objdump, "-h", elf).splitlines():
        p = line.split()
        if len(p) >= 4 and p[0].isdigit():
            secsize[p[1]] = int(p[2], 16)

    # symbols: bytes per (section, file); symbol address -> name per bank
    per_bank = collections.defaultdict(collections.Counter)
    per_file = collections.defaultdict(collections.Counter)
    at = collections.defaultdict(dict)       # section -> addr -> name
    unknown = collections.defaultdict(collections.Counter)
    for line in run(objdump, "-t", elf).splitlines():
        m = SYM.match(line)
        if not m:
            continue
        addr, sec, size, name = int(m.group(1), 16), m.group(2), \
            int(m.group(3), 16), m.group(4)
        if sec.startswith("*") or size == 0:
            continue
        f = owner(name, sec, names, pbanks)
        per_bank[sec][f] += size
        per_file[f][sec] += size
        at[sec][addr] = name
        if f == "(unknown)":
            unknown[sec][name] += size

    # calls into banks from resident wrappers, and calls to the wrappers
    enters = collections.defaultdict(set)    # resident fn -> {(bank, fn)}
    calls = collections.defaultdict(set)     # section -> {resident callee}
    sec = fn = None
    regs = {}
    current = None
    for line in run(objdump, "-d", "--no-show-raw-insn", elf).splitlines():
        m = SECTION.match(line)
        if m:
            sec = m.group(1)
            continue
        m = FUNC.match(line)
        if m:
            fn, regs, current = m.group(2), {}, None
            continue
        m = LOADIMM.match(line)
        if m:
            regs[m.group(1)] = int(m.group(2), 16)
            continue
        m = STOREBANK.match(line)
        if m:
            current = regs.get(m.group(1))
            continue
        m = CALL.match(line)
        if not m or sec is None:
            continue
        target = int(m.group(2), 16)
        resident_caller = not BANKSEC.match(sec)
        if 0xA000 <= target < 0xC000:
            if resident_caller and current is not None:
                tname = at.get(".bank%d" % current, {}).get(target,
                                                            hex(target))
                enters[fn].add((current, tname))
        elif target < 0xA000 and not resident_caller:
            # a banked function calling resident code
            for name in [n for a, n in at[".text"].items() if a == target]:
                calls[sec].add(name)

    bank_ids = sorted(int(BANKSEC.match(s).group(1))
                      for s in secsize if BANKSEC.match(s))
    out = []
    h = (lambda t: out.append("\n## " + t + "\n")) if md else \
        (lambda t: out.append("\n=== " + t + " ==="))

    h("Code banks: bytes used per source file")
    total_free = 0
    for b in bank_ids:
        s = ".bank%d" % b
        used = secsize[s]
        total_free += BANKSIZE - used
        files = collections.Counter(per_bank[s])
        rest = used - sum(files.values())
        if rest > 0:   # assembly labels and data loaded from files
            files["(no symbol size: assembly, images)"] = rest
        out.append("bank %2d: %5d used, %4d free  %s" % (
            b, used, BANKSIZE - used,
            ", ".join("%s %d" % (f, n) for f, n in files.most_common())))
    out.append("all banks: %d bytes free of %d" %
               (total_free, BANKSIZE * len(bank_ids)))

    h("Source files that span more than one code bank")
    for f in sorted(per_file):
        banks = sorted(int(BANKSEC.match(s).group(1))
                       for s in per_file[f] if BANKSEC.match(s))
        if len(banks) > 1:
            out.append("%-28s %s" % (f, ", ".join(
                "%d: %d" % (b, per_file[f][".bank%d" % b]) for b in banks)))

    h("Resident RAM per source file (all non-bank sections)")
    res = collections.Counter()
    for f, secs in per_file.items():
        for s, n in secs.items():
            if not BANKSEC.match(s) and not s.startswith(".debug") \
                    and s not in (".zp", ".zp.bss", ".zp.data"):
                res[f] += n
    for f, n in res.most_common():
        out.append("%6d  %s" % (n, f))
    out.append("%6d  total" % sum(res.values()))

    h("Calls between banks (through FAR wrappers)")
    edges = collections.defaultdict(set)     # (from, to) -> wrappers
    wrapper_banks = {w: {b for b, _ in t} for w, t in enters.items()}
    for s, callees in calls.items():
        b = int(BANKSEC.match(s).group(1))
        for w in callees:
            for t in wrapper_banks.get(w, ()):
                if t != b:
                    edges[(b, t)].add(w)
    for b in bank_ids:
        outs = sorted(t for (f, t) in edges if f == b)
        out.append("bank %2d -> %s" % (b, ", ".join(
            "%d (%s)" % (t, " ".join(sorted(edges[(b, t)]))) for t in outs)
            or "-"))
    out.append("")
    out.append("entered from resident code (wrapper -> bank:function):")
    for w in sorted(enters):
        out.append("  %-22s %s" % (w, ", ".join(
            "%d:%s" % e for e in sorted(enters[w]))))

    h("Primitives per code bank and source file (src/prims/prims.def)")
    fn_place = {}
    for s, addrs in at.items():
        for a, n in addrs.items():
            fn_place.setdefault(n, (s, owner(n, s, names, pbanks)))
    groups = collections.defaultdict(list)
    with open(os.path.join(root, "src/prims/prims.def")) as fh:
        for m in re.finditer(r'^[A-Z0-9]+\("((?:[^"\\]|\\.)*)",\s*(\w+)',
                             fh.read(), re.M):
            pname, func = m.groups()
            s, f = fn_place.get(func, ("(evaluator)" if func.startswith(
                "CTL_") else "(not found)", ""))
            groups[(s, f)].append(pname)
    total = 0
    for (s, f), ps in sorted(groups.items(), key=lambda kv: (
            int(BANKSEC.match(kv[0][0]).group(1)) if BANKSEC.match(kv[0][0])
            else 0, kv[0][1])):
        total += len(ps)
        out.append("%-11s %-26s %3d  %s" % (s, f, len(ps), " ".join(ps)))
    out.append("%d primitives" % total)

    if any(unknown.values()):
        h("Symbols with no source file found (counted as (unknown))")
        for s in sorted(unknown):
            for name, n in unknown[s].most_common():
                out.append("%-8s %5d  %s" % (s, n, name))

    print("\n".join(out))


if __name__ == "__main__":
    main()
