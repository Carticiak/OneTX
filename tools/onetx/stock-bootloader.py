#!/usr/bin/env python3
"""Put the bootloader of an official EdgeTX UF2 file into a OneTX UF2 file.

  tools/onetx/stock-bootloader.py <official.uf2> <onetx.uf2> <output.uf2>

Both must be for the same radio. The bootloader blocks can't simply be left
out: the installer erases flash by block number, so the numbering must stay
the same (see uf2_fat_write_block in radio/src/drivers/uf2_ghostfat.cpp).
"""
import re
import struct
import sys

BL_START, BL_SIZE = 0x08000000, 0x10000


def blocks(path):
    data = open(path, "rb").read()
    if not data or len(data) % 512:
        sys.exit(f"{path}: not a UF2 file")
    out = [bytearray(data[i:i + 512]) for i in range(0, len(data), 512)]
    for n, b in enumerate(out):
        magic = struct.unpack_from("<II", b) + struct.unpack_from("<I", b, 508)
        size, number, total = struct.unpack_from("<III", b, 16)
        if magic != (0x0A324655, 0x9E5D5157, 0x0AB16F30) or number != n or total != len(out):
            sys.exit(f"{path}: block {n} is damaged")
    return out


def bootloader(path, blks):
    for n in range(BL_SIZE // 256):
        if struct.unpack_from("<II", blks[n], 12) != (BL_START + n * 256, 256):
            sys.exit(f"{path}: no full bootloader at the start of the file")
    return b"".join(bytes(b[32:288]) for b in blks[:BL_SIZE // 256])


def device(blks):
    m = re.search(rb"\x9d\x0d\x65([a-z0-9]+)", bytes(blks[0][288:508]))
    return m.group(1) if m else None


def main():
    stock_path, onetx_path, out_path = sys.argv[1:4]
    stock, onetx = blocks(stock_path), blocks(onetx_path)
    if device(stock) is None or device(stock) != device(onetx):
        sys.exit(f"Different radios: {device(stock)} and {device(onetx)}")
    bl = bootloader(stock_path, stock)
    bootloader(onetx_path, onetx)
    for n in range(BL_SIZE // 256):
        onetx[n][32:288] = bl[n * 256:(n + 1) * 256]
    with open(out_path, "wb") as f:
        f.write(b"".join(onetx))
    print(f"{out_path}: {device(onetx).decode()}, official bootloader, OneTX firmware")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main()
