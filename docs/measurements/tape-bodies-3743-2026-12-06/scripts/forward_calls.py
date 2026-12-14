#!/usr/bin/env python3
"""forward_calls.py OBJECT...: the calls whose bytes depend on where the callee's definition is: R_X86_64_PLT32
relocations of .text against a function the same object defines (the unchanged compile wrote the call before it
met the definition; after it, a call of the same function is resolved in place and leaves no relocation)."""
import struct
import sys

for path in sys.argv[1:]:
    data = open(path, "rb").read()
    shoff, = struct.unpack_from("<Q", data, 0x28)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", data, 0x3A)
    sections = [struct.unpack_from("<IIQQQQIIQQ", data, shoff + i * shentsize) for i in range(shnum)]
    names = sections[shstrndx]
    def name(offset):
        end = data.index(b"\0", names[4] + offset)
        return data[names[4] + offset:end].decode()
    by_name = {name(s[0]): (i, s) for i, s in enumerate(sections)}
    symtab = by_name[".symtab"][1]
    text_index = by_name[".text"][0]
    symbols = [struct.unpack_from("<IBBHQQ", data, symtab[4] + i * 24) for i in range(symtab[5] // 24)]
    rela = by_name[".rela.text"][1]
    total = plt = forward = 0
    for i in range(rela[5] // 24):
        offset, info, addend = struct.unpack_from("<QQq", data, rela[4] + i * 24)
        total += 1
        if info & 0xFFFFFFFF == 4:
            plt += 1
            symbol = symbols[info >> 32]
            if symbol[3] == text_index and symbol[1] & 15 == 2:
                forward += 1
    functions = sum(1 for s in symbols if s[1] & 15 == 2 and s[3] == text_index)
    print(f"{path.split('/')[-1]}: functions {functions}, .text relocations {total}, PLT32 {plt}, of a function defined later in the unit {forward}")
