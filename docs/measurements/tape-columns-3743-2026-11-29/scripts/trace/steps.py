# steps.py: the capture's marks as intervals, and each interval's keys at several granularities.
#   import steps; S = steps.load(DIR)
# An interval runs from a mark to the next. Its kind is the mark's tag: 'file' (a file-scope declaration), 'enter'
# (a function's prologue and parameters), 'body' (one turn of the statement loop's switch), 'end' (what
# tape_cc_statement_end does after it), 'exit' (a function's epilogue).
import collections, struct

TAGS = ['file', 'enter', 'body', 'end', 'exit', 'unit']
VALUE_KINDS = ['NONE', 'IMM', 'LOCAL', 'GLOBAL', 'IND', 'IND_SLOT', 'REG', 'XMM', 'FLAGS', 'ADDR_LOCAL', 'ADDR_GLOBAL', 'REG_DISP', 'VOID', 'TYPEDEF', 'GLOBAL_GOT', 'BUILTIN']
V_IMM, V_LOCAL, V_GLOBAL, V_ADDR_LOCAL, V_ADDR_GLOBAL, V_TYPEDEF, V_GOT, V_BUILTIN = 1, 2, 3, 9, 10, 13, 14, 15

class Capture: pass

def load(d):
    S = Capture()
    S.kinds = open(d + '/kinds.bin', 'rb').read()
    n = len(S.kinds)
    S.data = struct.unpack('<%dI' % n, open(d + '/data.bin', 'rb').read())
    raw = open(d + '/marks.bin', 'rb').read()
    S.marks = [struct.unpack_from('<IIiIIIHBBI', raw, i * 32) for i in range(len(raw) // 32)]  # pos cp locals relocs fixups snap controls tag scope dead
    S.snap = open(d + '/snap.bin', 'rb').read()
    S.text = open(d + '/text.bin', 'rb').read()
    b = open(d + '/bindings.bin', 'rb').read()
    S.bind_raw = b
    m = open(d + '/members.bin', 'rb').read()
    S.members = struct.unpack('<%dI' % (2 * n), m)
    S.classes = open(d + '/classes.bin', 'rb').read()
    t = open(d + '/types.bin', 'rb').read()
    S.types = [struct.unpack_from('<BBBBB3xIIIIII', t, i * 32) for i in range(len(t) // 32)]  # kind flags abi bit_offset bit_width size align inner count first tag
    s = open(d + '/syms.bin', 'rb').read()
    S.syms = [struct.unpack_from('<QIIIIIBBH', s, i * 32) for i in range(len(s) // 32)]  # value size ident name type align section flags
    r = open(d + '/relocs.bin', 'rb').read()
    S.relocs = [struct.unpack_from('<IIiI', r, i * 16) for i in range(len(r) // 16)]  # offset sym addend type
    f = open(d + '/fixups.bin', 'rb').read()
    S.fixups = [struct.unpack_from('<IIiI', f, i * 16) for i in range(len(f) // 16)]
    try:
        nb = open(d + '/numbers.bin', 'rb').read()
        S.numbers = [struct.unpack_from('<QII', nb, i * 16) for i in range(len(nb) // 16)]  # bits type text
    except FileNotFoundError:
        S.numbers = None
    S.names = {}
    for l in open(d + '/kinds.txt'):
        k, sp = l.rstrip('\n').split(' ', 1); S.names[int(k)] = sp
    S.K = {v: k for k, v in S.names.items()}
    S.idents = [''] + [l.rstrip('\n') for l in open(d + '/idents.txt')]
    S.IDENT, S.INT, S.NUMBER, S.STRING = S.K['<identifier>'], S.K['<int>'], S.K['<number>'], S.K['<string>']
    S.DOT, S.ARROW = S.K['.'], S.K['->']
    return S

def binding(S, i):
    # type kind reg index flags imm(disp, sym)
    ty, kind, reg, index, flags, disp, sym = struct.unpack_from('<IBBBBiI', S.bind_raw, i * 16)
    return ty, kind, reg, index, flags, disp, sym

def type_class(S, ty):
    # tape_cc_class: a pointer's class is PTR (9); otherwise the base's.
    return 9 if (ty & 7) != 0 else S.classes[ty >> 4]

def intervals(S):
    out = []
    M = S.marks
    for i in range(len(M) - 1):
        a, b = M[i], M[i + 1]
        out.append((TAGS[a[7]], a[0], b[0], a[1], b[1], b[5], i))  # kind, pos0, pos1, cp0, cp1, snap offset of its code, mark index
    return out

def shape(S, p0, p1):
    names = S.names
    return ' '.join('i' if S.kinds[i] == S.IDENT else 'n' if S.kinds[i] == S.INT else names[S.kinds[i]] for i in range(p0, p1))

# A token's word in a key. level 0: the kind alone. level 1 ("handle"): a constant's value, an identifier's binding
# kind, type handle and (for a local) whether its displacement fits a byte, an enum constant's value, a member's
# name. level 2 ("class"): as 1 with a type's class for its handle and a member's class and offset for its name.
def sym_bits(S, sym, cp):
    if sym >= len(S.syms): return 0
    y = S.syms[sym]
    return (y[7] & 0x0c) | (1 if cp is not None and y[6] == 1 and (y[7] & 0x01) and y[0] < cp else 0)

def word(S, i, level, cp=None):
    k = S.kinds[i]
    if level == 0:
        return k
    if k == S.INT:
        return (k, S.data[i])
    if k == S.NUMBER:
        return (k, S.numbers[S.data[i]][:2]) if S.numbers is not None else (k, S.data[i])
    if k != S.IDENT:
        return k
    prev = S.kinds[i - 1]
    if prev == S.DOT or prev == S.ARROW:
        mt, mo = S.members[2 * i], S.members[2 * i + 1]
        if level == 1:
            return (k, 'm', S.data[i])
        return (k, 'm', type_class(S, mt), mo) if (mt, mo) != (0, 0) else (k, 'm?', S.data[i])
    ty, kind, reg, index, flags, disp, sym = binding(S, i)
    t = ty if level == 1 else type_class(S, ty)
    if kind == V_IMM:
        return (k, kind, t, disp, sym)
    if kind in (V_LOCAL, V_ADDR_LOCAL):
        return (k, kind, t, disp >= -128)
    if kind in (V_GLOBAL, V_ADDR_GLOBAL, V_GOT):
        # static, function; and whether it is code already written where the statement starts (a call is then direct)
        y = S.syms[sym] if sym < len(S.syms) else None
        return (k, kind, t, sym_bits(S, sym, cp))
    if kind == V_BUILTIN:
        return (k, kind, disp)
    if kind == 0:
        return (k, kind, S.data[i])   # no binding: a label's name, a declared name, a tag
    return (k, kind, t)

def key(S, p0, p1, level, cp=None):
    return tuple(word(S, i, level, cp) for i in range(p0, p1))

def code(S, x):
    # an interval's code as it was when the interval ended (before any later patch)
    return S.snap[x[5]:x[5] + (x[4] - x[3])]
