#!/usr/bin/env python3
"""Binary image -> $readmemh file: one 32-bit little-endian word per line, from address 0 of the RAM."""
import sys
from pathlib import Path


def convert(data: bytes) -> str:
    data += b"\0" * (-len(data) % 4)
    return "".join(f"{int.from_bytes(data[i:i + 4], 'little'):08x}\n" for i in range(0, len(data), 4))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("usage: bin2vmem.py app.bin app.vmem")
    Path(sys.argv[2]).write_text(convert(Path(sys.argv[1]).read_bytes()))
