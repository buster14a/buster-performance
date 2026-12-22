# frames.py PLAIN POOLED: every FDE of POOLED must be PLAIN's, in the same order: the same function (its place in its
# section), range, augmentation data and instructions, and a CIE of the same bytes and personality; .eh_frame_hdr must
# index each FDE, sorted. Prints the sizes and CIE counts.
import struct, sys
def load(path):
    d = open(path, 'rb').read()
    shoff, = struct.unpack_from('<Q', d, 40); n, sx = struct.unpack_from('<HH', d, 60)
    s = [struct.unpack_from('<IIQQQQIIQQ', d, shoff + 64 * i) for i in range(n)]
    st = s[sx][4]
    secs = {}
    for h in s:
        e = d.index(b'\0', st + h[0]); secs[d[st + h[0]:e].decode()] = h
    return d, secs
def where(secs, a):
    for name, h in secs.items():
        if h[2] & 2 and h[3] <= a < h[3] + max(h[5], 1) and not (h[2] & 0x400 and h[1] == 8):
            return name, a - h[3]
    return ('zero', a) if a == 0 else ('none', a)
def uleb(d, p):
    r = s = 0
    while True:
        b = d[p]; p += 1; r |= (b & 127) << s; s += 7
        if b < 128: return r, p
def frames(path):
    d, secs = load(path); h = secs['.eh_frame']; off, addr, size = h[4], h[3], h[5]
    p = 0; cies = {}; fdes = []
    while p < size:
        L, = struct.unpack_from('<I', d, off + p)
        if L == 0: p += 4; continue
        idv, = struct.unpack_from('<I', d, off + p + 4); body = off + p + 8; end = off + p + 4 + L
        if idv == 0:
            z = d.index(b'\0', body + 1); aug = d[body + 1:z].decode(); q = z + 1
            ca, q = uleb(d, q); da, q = uleb(d, q); ra, q = uleb(d, q); pers = None; lsda = 0xff; raw = bytearray(d[off + p:end])
            if aug[:1] == 'z':
                al, q = uleb(d, q)
                for c in aug[1:]:
                    if c == 'R': q += 1
                    elif c == 'L': lsda = d[q]; q += 1
                    elif c == 'P':
                        enc = d[q]; q += 1; f = addr + q - off
                        v, = struct.unpack_from('<i', d, q); t = v + (f if enc & 0x70 == 0x10 else 0)
                        pers = (enc, where(secs, t)); raw[q - off - p:q - off - p + 4] = b'\0\0\0\0'; q += 4
            cies[p] = (bytes(raw), pers, lsda)
        else:
            c = p + 4 - idv
            assert c in cies, (path, 'FDE at %#x points at %#x, no CIE' % (p, c))
            pc, rng = struct.unpack_from('<iI', d, body); pc += addr + body - off
            q = body + 8; al, q = uleb(d, q); lsda = None
            if al and cies[c][2] != 0xff:
                v, = struct.unpack_from('<i', d, q); lsda = where(secs, v + (addr + q - off if cies[c][2] & 0x70 == 0x10 else 0)) if v else 0
            tail = d[q + (4 if lsda is not None else 0):end]
            fdes.append((addr + p, pc, (where(secs, pc), rng, lsda, tail, cies[c])))
        p += 4 + L
    hdr = secs.get('.eh_frame_hdr'); bad = 0
    if hdr:
        o, a = hdr[4], hdr[3]; n, = struct.unpack_from('<I', d, o + 8)
        ent = [struct.unpack_from('<ii', d, o + 12 + 8 * i) for i in range(n)]
        want = sorted((pc - a, at - a) for at, pc, _ in fdes)
        bad = (sorted(ent) != want) + ([e[0] for e in ent] != sorted(e[0] for e in ent)) + (n != len(fdes))
    return size, len(cies), [f[2] for f in fdes], bad, '.note.gnu.property' in secs
a, b = frames(sys.argv[1]), frames(sys.argv[2])
same = a[2] == b[2]
if not same:
    for i, (x, y) in enumerate(zip(a[2], b[2])):
        if x != y: print('first difference: FDE', i, x, y); break
print('%s: .eh_frame %#x -> %#x, CIEs %d -> %d, %d FDEs %s, header %s, property %s -> %s' % ('ok   ' if same and not a[3] and not b[3] and len(a[2]) == len(b[2]) and a[4] == b[4] else 'WRONG', a[0], b[0], a[1], b[1], len(b[2]), 'alike' if same else 'DIFFER', 'right' if not b[3] else 'WRONG', a[4], b[4]))
sys.exit(0 if same and not a[3] and not b[3] else 1)
