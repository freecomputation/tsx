#!/usr/bin/env python3
"""Static bootstrap contract checks; does not execute the executive."""
import struct
from pathlib import Path

p = Path('build/tsx.elf').read_bytes()
assert p[:6] == b'\x7fELF\x02\x01'
assert struct.unpack_from('<H', p, 18)[0] == 62
entry, phoff = struct.unpack_from('<QQ', p, 24)
entsize, count = struct.unpack_from('<HH', p, 54)
loads = []
for i in range(count):
    typ, flags, off, va, pa, filesz, memsz, align = struct.unpack_from('<II6Q', p, phoff + i * entsize)
    if typ == 1:
        assert va == pa and 0x100000 <= pa < pa + memsz <= 0x200000
        assert not (flags & 1 and flags & 2)
        assert off + filesz <= len(p) and filesz <= memsz
        loads.append((flags, va, memsz))
assert len(loads) == 2
assert any(flags & 1 and va <= entry < va + size for flags, va, size in loads)
magic = struct.pack('<I', 0xe85250d6)
idx = next(i for i in range(0, min(len(p)-15, 32768), 8) if p[i:i+4] == magic)
m, arch, length, checksum = struct.unpack_from('<4I', p, idx)
assert arch == 0 and length == 24 and (m + arch + length + checksum) % 2**32 == 0
assert struct.unpack_from('<HHI', p, idx+16) == (0, 0, 8)
assert idx + length <= 32768
print('PASS: ELF64, entry point, identity-mapped LOAD segments, W^X segment flags and Multiboot2 header')
