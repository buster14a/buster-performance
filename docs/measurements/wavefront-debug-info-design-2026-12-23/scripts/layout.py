# The design's object layout, written by hand and read by gdb, lldb, binutils, LLVM's tools and valgrind: inline names,
# functions and scopes as offset pairs from one base address (DW_FORM_rnglistx), an address slot for each global, label
# and inlined call, bit-fields, an enum, a thread-local and macros. Linked by GNU ld and lld, with and without PIE and
# --gc-sections, together with a second unit that nothing uses.
#   python3 -I layout.py [BUSTER_LD]
# BUSTER_LD is buster's linker, a build of buster's build/buster-ld; without it the fifth link is left out.
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import DWARFDUMP, READELF, SYMBOLIZER, assemble, must, path, run
from dwarf import NO_STACK, Lists, addresses, aranges, line_program, reg, relocations, slot, string, u3

SOURCE = '''typedef unsigned int u32;
typedef struct Node Node;
struct Node { Node *next; u32 flags : 3; u32 rest : 29; };
enum Color { RED, BLUE = 5 };
int g = 7;
static u32 h;
static _Thread_local int t = 3;
static int leaf(int x)
{
    int y = x + 1;
    {
        int z = y * 2;
        y += z;
    }
    return y;
}
static inline int sq(int v) { return v * v; }
int main(int argc, char **argv)
{
    Node n = { 0, 5, argc };
    int s = leaf(argc);
    h = 4;
    s += sq(s);
done:
    return s + g + h + t + n.rest;
}
'''
CODE = '''\t.intel_syntax noprefix
\t.text
.Ltext0:
\t.type leaf,@function
leaf:\t.cfi_startproc
\tpush rbp
\t.cfi_def_cfa_offset 16
\t.cfi_offset rbp,-16
\tmov rbp,rsp
\t.cfi_def_cfa_register rbp
\tpush rbx
\tpush r13
\t.cfi_offset rbx,-24
\t.cfi_offset r13,-32
\tsub rsp,256
\tmovsxd rbx,edi
.L10:\tlea eax,[rbx+1]
\tmov r13d,eax
.L12:\tmov eax,r13d
\timul eax,eax,2
.L12b:\tmov dword ptr [rbp-24],eax
.L13:\tmov eax,dword ptr [rbp-24]
\tadd r13d,eax
.L15:\tmov eax,r13d
\tjmp .L16
.L16:\tmov rbx,qword ptr [rbp-8]
\tmov r13,qword ptr [rbp-16]
\tleave
\t.cfi_def_cfa rsp,8
\t.cfi_restore rbp
\t.cfi_restore rbx
\t.cfi_restore r13
\tret
\t.cfi_endproc
.Lleaf_end:\t.size leaf,.-leaf
\t.globl main
\t.type main,@function
main:\t.cfi_startproc
\tpush rbp
\t.cfi_def_cfa_offset 16
\t.cfi_offset rbp,-16
\tmov rbp,rsp
\t.cfi_def_cfa_register rbp
\tpush rbx
\tpush r13
\t.cfi_offset rbx,-24
\t.cfi_offset r13,-32
\tsub rsp,256
\tmovsxd rbx,edi
\tmov qword ptr [rbp-24],rsi
.L20:\tmov qword ptr [rbp-40],0
\tmov eax,ebx
\tshl eax,3
\tor eax,5
\tmov dword ptr [rbp-32],eax
.L21:\tmov edi,ebx
\tcall leaf
\tmov r13d,eax
.L22:\tmov dword ptr [rip+h],4
.L23:\tmov dword ptr [rbp-48],r13d
.Lin0:\tmov eax,dword ptr [rbp-48]
\timul eax,dword ptr [rbp-48]
.Lin1:\tadd r13d,eax
.L25:\tmov eax,r13d
\tadd eax,dword ptr [rip+g]
\tadd eax,dword ptr [rip+h]
\tadd eax,dword ptr fs:[t@tpoff]
\tmov ecx,dword ptr [rbp-32]
\tshr ecx,3
\tadd eax,ecx
\tjmp .L26
.L26:\tmov rbx,qword ptr [rbp-8]
\tmov r13,qword ptr [rbp-16]
\tleave
\t.cfi_def_cfa rsp,8
\t.cfi_restore rbp
\t.cfi_restore rbx
\t.cfi_restore r13
\tret
\t.cfi_endproc
.Lmain_end:\t.size main,.-main
\t.data
\t.zero 64
\t.globl g
\t.type g,@object
\t.size g,4
g:\t.long 7
\t.bss
\t.zero 32
\t.type h,@object
\t.size h,4
h:\t.zero 4
\t.section .data.unused,"aw",@progbits
\t.type unused,@object
\t.size unused,4
unused:\t.long 9
\t.section .tdata,"awT",@progbits
\t.type t,@object
\t.size t,4
t:\t.long 3
\t.att_syntax
'''


ABBREVIATIONS = '''\t.section .debug_abbrev,"",@progbits
.Lab:\t.byte 1,0x11,1,0x10,0x17,0x73,0x17,0x74,0x17,0x79,0x17
\t.uleb128 0x8c
\t.byte 0x17,0x11,1,0x12,6,0x13,5,0x25,8,3,8,0x1b,8,0,0
\t.byte 2,0x24,0,0x3e,0xb,0xb,0xb,3,8,0,0
\t.byte 3,0xf,0,0x49,0x13,0,0
\t.byte 4,0x16,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,3,8,0,0
\t.byte 5,0x13,1,0xb,0xf,0x3a,0x21,1,0x3b,0xf,3,8,0,0
\t.byte 6,0xd,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,0x38,0xf,3,8,0,0
\t.byte 7,0xd,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,0xd,0xb,0x6b,0xf,3,8,0,0
\t.byte 8,4,1,0x49,0x13,0xb,0xb,0x3a,0x21,1,0x3b,0xf,3,8,0,0
\t.byte 9,0x28,0,0x1c,0xf,3,8,0,0
\t.byte 10,0x2e,1,0x49,0x13,0x3a,0x21,1,0x3b,0xf,0x55,0x23,0x40,0x18,0x27,0x19,3,8,0,0
\t.byte 11,0x2e,1,0x49,0x13,0x3a,0x21,1,0x3b,0xf,0x55,0x23,0x40,0x18,0x27,0x19,0x3f,0x19,3,8,0,0
\t.byte 12,5,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,2,0x22,3,8,0,0
\t.byte 13,0x34,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,2,0x22,3,8,0,0
\t.byte 14,0xb,1,0x55,0x23,0,0
\t.byte 15,0x34,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,2,0x18,0x3f,0x19,3,8,0,0
\t.byte 16,0x34,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,2,0x18,3,8,0,0
\t.byte 17,0x2e,1,0x49,0x13,0x3a,0x21,1,0x3b,0xf,0x20,0x21,3,0x27,0x19,3,8,0,0
\t.byte 18,5,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,3,8,0,0
\t.byte 19,0x1d,1,0x31,0x13,0x11,0x1b,0x12,6,0x58,0x21,1,0x59,0xf,0x57,0xb,0,0
\t.byte 20,5,0,0x31,0x13,2,0x18,0,0
\t.byte 21,0xa,0,0x3a,0x21,1,0x3b,0xf,0x11,0x1b,3,8,0,0
\t.byte 0
'''
lists = Lists()
rng = lists.rng
ref = lambda t: '\t.long .Lt_%s-.Lcu\n' % t
at = lambda offset: '\t.byte 4,%s\n' % slot(offset)
own = lambda k: '\t.byte 2,0xa1,%d\n' % k  # DW_OP_addrx
loc = lambda *entries: lists.loc(*((a, b, reg(r)) for a, b, r in entries))


def entry(code, *parts):
    return '\t.byte %d\n' % code + ''.join(parts)


info = '''\t.section .debug_info,"",@progbits
.Lcu:\t.long .Le-.Ls
.Ls:\t.short 5
\t.byte 1,8
\t.long .Lab
\t.byte 1
\t.long .Lline,.Laddr_base,.Lrng_base,.Lmacro,.Lloc_base
\t.quad .Ltext0
\t.long .Lmain_end-.Ltext0
\t.short 0x1d
''' + string('buster wavefront') + string('t.c') + string('/proj')
end = '\t.byte 0\n'
types = {
    'int': entry(2, '\t.byte 5,4\n', string('int')),
    'uint': entry(2, '\t.byte 7,4\n', string('unsigned int')),
    'char': entry(2, '\t.byte 6,1\n', string('char')),
    'u32': entry(4, ref('uint'), u3('1'), string('u32')),
    'S': entry(5, '\t.byte 16\n', u3('3'), string('Node'), entry(6, ref('NodeP'), u3('3'), '\t.byte 0\n', string('next')),
               entry(7, ref('u32'), u3('3'), '\t.byte 3\n\t.uleb128 64\n', string('flags')), entry(7, ref('u32'), u3('3'), '\t.byte 29\n\t.uleb128 67\n', string('rest')), end),
    'Node': entry(4, ref('S'), u3('2'), string('Node')),
    'NodeP': entry(3, ref('Node')),
    'charP': entry(3, ref('char')),
    'charPP': entry(3, ref('charP')),
    'Color': entry(8, ref('uint'), '\t.byte 4\n', u3('4'), string('Color'), entry(9, '\t.byte 0\n', string('RED')), entry(9, '\t.byte 5\n', string('BLUE')), end),
}
info += ''.join('.Lt_%s:\n%s' % kv for kv in types.items())
info += '.Lt_sq:\n' + entry(17, ref('int'), u3('17'), string('sq'), '.Lt_sqv:\n', entry(18, ref('int'), u3('17'), string('v')), end)
info += entry(10, ref('int'), u3('8'), rng('leaf', '.Lleaf_end'), '\t.byte 1,0x9c\n', string('leaf'),
              entry(12, ref('int'), u3('8'), loc(('leaf', '.L10', 5), ('.L10', '.L16', 3)), string('x')), entry(13, ref('int'), u3('10'), loc(('.L12', '.L16', 13)), string('y')),
              entry(14, rng('.L12', '.L15'), entry(16, ref('int'), u3('12'), at(-40), string('z')), end), end)
info += entry(11, ref('int'), u3('18'), rng('main', '.Lmain_end'), '\t.byte 1,0x9c\n', string('main'),
              entry(12, ref('int'), u3('18'), loc(('main', '.L20', 5), ('.L20', '.L26', 3)), string('argc')), entry(16, ref('charPP'), u3('18'), at(-40), string('argv')),
              entry(16, ref('Node'), u3('20'), at(-56), string('n')), entry(13, ref('int'), u3('21'), loc(('.L22', '.L26', 13)), string('s')),
              entry(19, ref('sq'), '\t.byte 3\n\t.long .Lin1-.Lin0\n', u3('23'), '\t.byte 10\n', entry(20, ref('sqv'), at(-64)), end), entry(21, u3('24'), '\t.byte 4\n', string('done')), end)
info += entry(15, ref('int'), u3('5'), own(0), string('g')) + entry(16, ref('u32'), u3('6'), own(1), string('h')) + entry(16, ref('int'), u3('7'), own(2), string('unused'))
info += entry(16, ref('int'), u3('7'), '\t.byte 10,0x0e\n\t.quad t@dtpoff\n\t.byte 0xe0\n', string('t')) + end + '.Le:\n'


ROWS = [('leaf', 9, 0, 0), ('.L10', 10, 9, 10), ('.L12', 12, 13, 0), ('.L12b', 12, 17, 0), ('.L13', 13, 9, 0), ('.L15', 15, 5, 0), ('.L16', 16, 1, 11), ('main', 19, 0, 0),
        ('.L20', 20, 10, 10), ('.L21', 21, 13, 0), ('.L22', 22, 5, 0), ('.L23', 23, 10, 0), ('.Lin0', 17, 38, 0), ('.Lin1', 23, 7, 0), ('.L25', 25, 5, 0), ('.L26', 26, 1, 11)]
rest = addresses(['g', 'h', 'unused', '.Lin0', '.L25']) + lists.sections() + line_program('t.c', ROWS, '.Lmain_end') + aranges('.Lmain_end') + '''\t.section .debug_macro,"",@progbits
.Lmacro:\t.short 5
\t.byte 2
\t.long .Lline
\t.byte 1,0
\t.string "__STDC__ 1"
\t.byte 3,0,1
\t.byte 1,4
\t.string "TWICE(v) ((v)*2)"
\t.byte 1,5
\t.string "LIMIT 40"
\t.byte 4,0
''' + NO_STACK
first = assemble(CODE + ABBREVIATIONS + info + rest, 'first.o')

# A unit whose only function nothing calls: section GC drops its text, and its debug information must not get in the way.
dead = Lists()
second = assemble('''\t.section .text.dead,"ax",@progbits
.Ltext0:\t.globl dead
\t.type dead,@function
dead:\tpushq %rbp
\tmovq %rsp,%rbp
\tmovl $1,%eax
\tleave
\tret
.Lend:\t.size dead,.-dead
\t.section .debug_abbrev,"",@progbits
.Lab:\t.byte 1,0x11,1,0x10,0x17,0x74,0x17,0x11,1,0x12,6,0x13,5,0x25,8,3,8,0x1b,8,0,0
\t.byte 2,0x2e,0,0x55,0x23,0x40,0x18,3,8,0,0
\t.byte 0
\t.section .debug_info,"",@progbits
.Lcu:\t.long .Le-.Ls
.Ls:\t.short 5
\t.byte 1,8
\t.long .Lab
\t.byte 1
\t.long .Lline,.Lrng_base
\t.quad .Ltext0
\t.long .Lend-.Ltext0
\t.short 0x1d
''' + string('buster wavefront') + string('d.c') + string('/proj') + '\t.byte 2\n' + dead.rng('.Ltext0', '.Lend') + '\t.byte 1,0x9c\n' + string('dead') + '\t.byte 0\n.Le:\n'
                  + dead.sections() + line_program('d.c', [('dead', 1, 1, 0)], '.Lend') + aranges('.Lend') + NO_STACK, 'second.o')

count = relocations(run([READELF, '-rW', first]))
print('debug relocations of the first unit:', ', '.join('%s %d' % r for r in count), '| in all', sum(n for _, n in count))
with open(path('t.c'), 'w') as f:
    f.write(SOURCE)
GDB = ['gdb', '-nx', '-batch', '-ex', 'set debuginfod enabled off', '-ex', 'set style enabled off', '-ex', 'set confirm off', '-ex', 'set substitute-path /proj ' + os.path.dirname(first)]
links = [('GNU ld', ['-no-pie']), ('GNU ld, PIE', ['-pie']), ('GNU ld, --gc-sections', ['-no-pie', '-Wl,--gc-sections']), ('lld, --gc-sections', ['-fuse-ld=lld', '-no-pie', '-Wl,--gc-sections'])]
if len(sys.argv) > 1:
    links += [('buster-ld', ['-fuse-ld=' + os.path.abspath(sys.argv[1]), '-no-pie']), ('buster-ld, --gc-sections', ['-fuse-ld=' + os.path.abspath(sys.argv[1]), '-no-pie', '-Wl,--gc-sections'])]
answers = {}
for name, flags in links:
    exe = path('layout-' + re.sub(r'\W+', '-', name))
    must(['clang', *flags, first, second, '-o', exe])
    print('\n== %s: llvm-dwarfdump --verify: %s | readelf warnings: %s' % (
        name, run([DWARFDUMP, '--verify', exe]).splitlines()[-1], [l for l in run(['readelf', '-wilaRmor', exe]).splitlines() if 'arning' in l] or 'none'))
    symbols = {l.split()[2]: int(l.split()[0], 16) for l in run(['nm', exe]).splitlines() if len(l.split()) == 3}
    gdb = run([*GDB, '-ex', 'p g', '-ex', 'info address g', '-ex', 'info address leaf', '-ex', 'p unused', '-ex', 'info address dead', '-ex', 'break leaf', '-ex', 'run', '-ex', 'bt', '-ex', 'next', '-ex', 'next',
               '-ex', 'info locals', '-ex', 'up', '-ex', 'p n', '-ex', 'p (enum Color)5', '-ex', 'p TWICE(LIMIT)', '-ex', 'ptype Node', '-ex', 'watch h', '-ex', 'continue', '-ex', 'p t', '-ex', 'p h', '-ex', 'p &h',
               '-ex', 'step', '-ex', 'bt', '-ex', 'info args', '-ex', 'break main:done', '-ex', 'continue', '-ex', 'info line', exe])
    said = re.sub(r'(?m)^(\[Thread|Using host|\s*$).*\n?', '', gdb).rstrip()
    # the same answers but for the addresses, so that each kind of link is printed once
    key = re.sub(r'0x[0-9a-f]+', '0x..', re.sub(r'\$\d+ =', '$ =', said))
    if key in answers:
        print('gdb answers as for %s' % answers[key])
    else:
        answers[key] = name
        print(said)
    if name == 'GNU ld':
        inlined = next(int(l.split(':')[0], 16) for l in run(['objdump', '-d', '--no-show-raw-insn', exe]).splitlines() if 'imul' in l and '(%rbp)' in l)
        out = run(['lldb', '-b', '-o', 'settings set target.source-map /proj ' + os.path.dirname(first), '-o', 'target variable g h', '-o', 'b t.c:13', '-o', 'run', '-o', 'bt 2', '-o', 'frame variable', '-o', 'up',
                   '-o', 'frame variable', '-o', 'target variable t', '-o', 'b -a 0x%x' % inlined, '-o', 'continue', '-o', 'bt 2', '-o', 'frame variable', '-o', 'kill', exe])
        print('-- lldb')
        print('\n'.join(l for l in out.splitlines() if re.search(r'^\((int|u32|Node|char)|^  (next|flags|rest) =|frame #', l)))
        print('-- the inlined call: llvm-symbolizer', run([SYMBOLIZER, '-i', '--obj=' + exe, hex(inlined)]).split('\n')[:4], '| addr2line', run(['addr2line', '-f', '-i', '-e', exe, hex(inlined)]).split(), '| elfutils', run(['eu-addr2line', '-f', '-i', '-e', exe, hex(inlined)]).split())
        print('-- a global by address: llvm-symbolizer', run([SYMBOLIZER, '--obj=' + exe, 'DATA 0x%x' % symbols['h']]).split('\n')[:2])
