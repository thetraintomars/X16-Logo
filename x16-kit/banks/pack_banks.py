#!/usr/bin/env python3
"""pack_banks.py [--id XY] OUT.BNK first_bank bank1.bin [bank2.bin ...]

Part of x16-kit (MIT licence; see README.md). Pads each raw bank image
to 8 KB and writes the signature bankload.c checks in its last 4 bytes:
the two letters XY (default BK), the bank's number, and $5A. The result
is a headerless file the KERNAL loads at $A000 into consecutive RAM
banks (bank_load). Each image may hold at most 8,188 bytes; the linker
script should check that too, with an ASSERT.
"""
import sys

BANK = 0x2000
SIG = 4


def main():
    args = sys.argv[1:]
    ident = "BK"
    if args[:1] == ["--id"]:
        ident, args = args[1], args[2:]
    if len(ident) != 2 or len(args) < 3:
        sys.exit(__doc__.split("\n")[0])
    out, first, images = args[0], int(args[1]), args[2:]
    data = bytearray()
    for i, path in enumerate(images):
        with open(path, "rb") as f:
            code = f.read()
        if len(code) > BANK - SIG:
            sys.exit(f"{path}: {len(code)} bytes, bank holds {BANK - SIG}")
        bank = first + i
        data += code + bytes(BANK - SIG - len(code)) + ident.encode("ascii") + bytes([bank, 0x5A])
        print(f"  bank {bank}: {len(code):5d} / {BANK - SIG} bytes")
    with open(out, "wb") as f:
        f.write(data)


if __name__ == "__main__":
    main()
