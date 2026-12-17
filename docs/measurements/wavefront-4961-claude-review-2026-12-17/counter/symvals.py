# Print NAME=VALUE (32-bit) for each defined OBJECT symbol of an ELF64 relocatable object.
import struct, sys
b = open(sys.argv[1], 'rb').read()
shoff, = struct.unpack_from('<Q', b, 0x28)
shentsize, shnum, shstrndx = struct.unpack_from('<HHH', b, 0x3A)
secs = []
for i in range(shnum):
    name, typ, flags, addr, off, size, link, info, align, entsize = struct.unpack_from('<IIQQQQIIQQ', b, shoff + i * shentsize)
    secs.append((name, typ, off, size, link, entsize))
shstr = secs[shstrndx]
def sname(n):
    s = b[shstr[2] + n:]
    return s[:s.index(0)].decode()
out = []
for (name, typ, off, size, link, entsize) in secs:
    if typ != 2:
        continue
    strtab = secs[link]
    for k in range(size // 24):
        st_name, st_info, st_other, st_shndx, st_value, st_size = struct.unpack_from('<IBBHQQ', b, off + k * 24)
        if (st_info & 15) != 1 or st_shndx == 0 or st_shndx >= 0xff00:
            continue
        s = b[strtab[2] + st_name:]
        nm = s[:s.index(0)].decode()
        tsec = secs[st_shndx]
        if tsec[1] == 8:
            v = 0
        else:
            v, = struct.unpack_from('<i', b, tsec[2] + st_value)
        out.append((nm, v))
print(' '.join('%s=%d' % x for x in sorted(out)))
