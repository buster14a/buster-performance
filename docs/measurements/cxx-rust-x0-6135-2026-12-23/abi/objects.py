#!/usr/bin/env python3
"""buster#6135, X0.4: what one ELF object holds, as a row of objects.tsv. usage: objects.py UNIT KIND OBJECT"""
import collections
import struct
import sys

unit, kind, path = sys.argv[1:]
data = open(path, "rb").read()
shoff = struct.unpack_from("<Q", data, 40)[0]
shnum = struct.unpack_from("<H", data, 60)[0]
strndx = struct.unpack_from("<H", data, 62)[0]
first = struct.unpack_from("<IIQQQQIIQQ", data, shoff)
shnum = shnum or first[5]
strndx = first[6] if strndx == 0xffff else strndx
sections = [struct.unpack_from("<IIQQQQIIQQ", data, shoff + 64 * i) for i in range(shnum)]
names = data[sections[strndx][4]:sections[strndx][4] + sections[strndx][5]]
n = collections.Counter()
for name, type_, flags, addr, offset, size, link, info, align, entsize in sections:
    text = names[name:names.index(b"\0", name)].decode()
    n["groups"] += type_ == 17
    n["relocations"] += size // 24 if type_ == 4 else 0
    n["text"] += size if flags & 4 else 0
    n["tables"] += text.startswith(".gcc_except_table")
    n["table_bytes"] += size if text.startswith(".gcc_except_table") else 0
    n["frames"] += size if text == ".eh_frame" else 0
    n["symbols"] += size // 24 if type_ == 2 else 0
print("\t".join(map(str, (unit, kind, len(data), shnum, n["groups"], n["symbols"], n["relocations"], n["text"], n["tables"], n["table_bytes"], n["frames"]))))
