# Writers of hand-made DWARF 5 sections as assembler text, in the forms the design uses.
import re

# Forms: 1 addr, 5 data2, 6 data4, 8 string, 0xb data1, 0xf udata, 0x13 ref4, 0x17 sec_offset, 0x18 exprloc,
# 0x19 flag_present, 0x21 implicit_const, 0x22 loclistx, 0x23 rnglistx


def string(s):
    return '\t.string "%s"\n' % s


def u3(e):
    """An expression as a LEB128 number of three bytes, however small it is."""
    return '\t.byte ((%s)&0x7f)|0x80,(((%s)>>7)&0x7f)|0x80,((%s)>>14)&0x7f\n' % (e, e, e)


def u4(e):
    """The same in four bytes, for offsets of 2 MiB and more."""
    return '\t.byte ((%s)&0x7f)|0x80,(((%s)>>7)&0x7f)|0x80,(((%s)>>14)&0x7f)|0x80,((%s)>>21)&0x7f\n' % (e, e, e, e)


def s3(v):
    """A signed number of three bytes, as a list of values."""
    v &= (1 << 21) - 1
    return '%d,%d,%d' % (0x80 | (v & 0x7f), 0x80 | ((v >> 7) & 0x7f), (v >> 14) & 0x7f)


def section(name):
    return '\t.section %s,"",@progbits\n' % name


def table(name, base, items):
    """.debug_rnglists or .debug_loclists: a header, the offset of each list from .L<base>_base, and the lists."""
    offsets = ''.join('\t.long .L%s%d-.L%s_base\n' % (base, k, base) for k in range(len(items)))
    lists = ''.join('.L%s%d:\n%s' % (base, k, x) for k, x in enumerate(items))
    return (section(name) + '\t.long .L%se-.L%ss\n.L%ss:\t.short 5\n\t.byte 8,0\n\t.long %d\n.L%s_base:' % (base, base, base, len(items), base)
            + offsets + lists + '.L%se:\n' % base)


class Lists:
    """The location and range lists of one unit whose base address is the label .Ltext0. With `later`, a set of labels,
    the lists that start at one of them first name a base of their own: the label `base`, in slot `slot` of .debug_addr.
    `number` writes the offsets."""

    def __init__(self, later=(), base='.Ltext0', slot=0, number=u3):
        self.locations, self.ranges = [], []
        self.later, self.base, self.slot, self.number = later, base, slot, number

    def begin(self, a):
        return '\t.byte 1,%d\n' % self.slot if a in self.later else ''  # DW_RLE_base_addressx, DW_LLE_base_addressx

    def pair(self, a, b):
        base = self.base if a in self.later else '.Ltext0'
        return '\t.byte 4\n' + self.number('%s-%s' % (a, base)) + self.number('%s-%s' % (b, base))

    def loc(self, *entries):
        """(from, to, the expression's bytes) of one variable; returns its number, as DW_FORM_loclistx."""
        self.locations.append(self.begin(entries[0][0]) + ''.join(self.pair(a, b) + '\t.byte %d,%s\n' % (len(e.split(',')), e) for a, b, e in entries) + '\t.byte 0\n')
        return u3(str(len(self.locations) - 1))

    def rng(self, a, b):
        self.ranges.append(self.begin(a) + self.pair(a, b) + '\t.byte 0\n')
        return u3(str(len(self.ranges) - 1))

    def sections(self):
        """A table without a list is left out: readelf 2.42 warns about its unused bytes."""
        return ''.join(table(n, b, l) for n, b, l in (('.debug_rnglists', 'rng', self.ranges), ('.debug_loclists', 'loc', self.locations)) if l)


def reg(n):
    return '%d' % (0x50 + n)  # DW_OP_reg0 and up


def slot(offset):
    return '0x91,' + s3(offset)  # DW_OP_fbreg: an offset from the canonical frame address


def line_program(name, rows, end, text='.Ltext0', directory='/proj'):
    """.debug_line with one file. rows: (label, line, column, 10 for prologue_end or 11 for epilogue_begin or 0)."""
    out = section('.debug_line') + '''.Lline:\t.long .Lle-.Lls
.Lls:\t.short 5
\t.byte 8,0
\t.long .Lp-.Lh
.Lh:\t.byte 1,1,1,-3,14,13,0,1,1,1,1,0,0,0,1,0,0,1,1,1,8,1
\t.string "%s"
\t.byte 2,1,8,2,0xb,2
\t.string "%s"
\t.byte 0
\t.string "%s"
\t.byte 0
.Lp:\t.byte 0,9,2
\t.quad %s
''' % (directory, name, name, text)
    line, at, marked = 1, text, True
    for label, l, c, flag in rows:
        if (l != line) != marked:
            marked = not marked
            out += '\t.byte 6\n'
        out += '\t.byte 5,%d%s\n\t.byte 3\n\t.sleb128 %d\n\t.byte 2\n\t.uleb128 %s-%s\n\t.byte 1\n' % (c, ',%d' % flag if flag else '', l - line, label, at)
        line, at = l, label
    return out + '\t.byte 2\n\t.uleb128 %s-%s\n\t.byte 0,1,1\n.Lle:\n' % (end, at)


def addresses(symbols):
    """.debug_addr, whose slots DW_OP_addrx names."""
    return section('.debug_addr') + '\t.long .Lae-.Las\n.Las:\t.short 5\n\t.byte 8,0\n.Laddr_base:\t.quad %s\n.Lae:\n' % ','.join(symbols)


def aranges(end, text='.Ltext0'):
    """.debug_aranges: the unit's code as one range, 48 bytes. elfutils finds no unit without it."""
    return section('.debug_aranges') + '''\t.long .Lxe-.Lxs
.Lxs:\t.short 2
\t.long .Lcu
\t.byte 8,0,0,0,0,0
\t.quad %s,%s-%s,0,0
.Lxe:
''' % (text, end, text)


NO_STACK = section('.note.GNU-stack')


def relocations(readelf_r):
    """The debug relocations in the output of llvm-readelf -rW, by section."""
    return [(n, int(c)) for n, c in re.findall(r"Relocation section '\.rela(\.debug[^']*)' .*contains (\d+)", readelf_r)]
