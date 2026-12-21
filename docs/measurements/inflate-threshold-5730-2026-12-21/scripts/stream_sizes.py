import struct, sys, glob, collections

def streams(path):
    data = open(path,'rb').read()
    if data[:4] != b'\x7fELF' or data[4] != 2:
        return []
    e_shoff, = struct.unpack_from('<Q', data, 0x28)
    e_shentsize, e_shnum, e_shstrndx = struct.unpack_from('<HHH', data, 0x3a)
    secs = []
    for i in range(e_shnum):
        off = e_shoff + i*e_shentsize
        sh = struct.unpack_from('<IIQQQQIIQQ', data, off)
        secs.append(sh)
    shstr = secs[e_shstrndx]
    names = data[shstr[4]:shstr[4]+shstr[5]]
    out = []
    for sh in secs[1:]:
        name_off, sh_type, flags, addr, offset, size, link, info, align, entsize = sh
        if (flags & 0x800) and sh_type != 8: # SHF_COMPRESSED, not NOBITS
            if offset + 24 <= len(data):
                ch_type, ch_reserved, ch_size, ch_addralign = struct.unpack_from('<IIQQ', data, offset)
                if ch_type == 1: # ELFCOMPRESS_ZLIB
                    name = names[name_off:names.find(b'\0', name_off)].decode(errors='replace')
                    out.append((name, ch_size, size-24))
    return out

for group in sys.argv[1:]:
    files = sorted(glob.glob(f'/home/david/buster-fast-bench/5730-opencode/inputs/{group}/*.o'))
    ss = []
    for f in files:
        ss.extend(streams(f))
    hist = collections.Counter()
    for name, ch_size, clen in ss:
        b = 0 if ch_size < 1024 else 1 if ch_size < 2048 else 2 if ch_size < 3072 else 3 if ch_size < 4096 else 4
        hist[b]+=1
    print(f'{group}: streams={len(ss)} out={sum(x[1] for x in ss)} in={sum(x[2] for x in ss)}')
    print('  <1K %d 1-2K %d 2-3K %d 3-4K %d >=4K %d' % (hist[0],hist[1],hist[2],hist[3],hist[4]))
    small = sorted((x[1] for x in ss if x[1] < 4096))
    if small:
        print('  under4K sizes:', small)
