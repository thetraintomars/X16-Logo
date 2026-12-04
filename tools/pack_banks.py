#!/usr/bin/env python3
"""pack_banks.py OUT.BNK first_bank bank1.bin [bank2.bin ...]

Pads each raw bank image to 8 KB and writes the signature the loader
checks (last 4 bytes: 'L', 'G', bank number, 0x5A). The result is a
headerless file loaded at $A000 into consecutive RAM banks.
"""
import sys

BANK = 0x2000
SIG = 4


def main():
    out, first, images = sys.argv[1], int(sys.argv[2]), sys.argv[3:]
    data = bytearray()
    for i, path in enumerate(images):
        with open(path, "rb") as f:
            code = f.read()
        if len(code) > BANK - SIG:
            sys.exit(f"{path}: {len(code)} bytes, bank holds {BANK - SIG}")
        bank = first + i
        data += code + bytes(BANK - SIG - len(code)) + bytes([ord("L"), ord("G"), bank, 0x5A])
        print(f"  bank {bank}: {len(code):5d} / {BANK - SIG} bytes")
    with open(out, "wb") as f:
        f.write(data)


if __name__ == "__main__":
    main()
