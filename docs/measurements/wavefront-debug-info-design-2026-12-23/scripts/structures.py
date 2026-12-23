# Structures passed in registers, read as pieces in gdb and lldb at each instruction before and after they are stored: one
# whose first half is padding, so that only its second half is passed; one of 12 bytes in two registers; and one whose
# first register is reused before its second half is stored, with a place for each half and without.
#   python3 -I structures.py
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import DWARFDUMP, assemble, must, path, run
from dwarf import NO_STACK, Lists, line_program, section, slot, string, u3

# struct P { long : 64; long b; } arrives in rdi, struct Q { int a, b; float c; } in rdi and xmm0, and
# struct R { long a, b; } in rdi and rsi
CODE = '''\t.text
.Ltext0:\t.type pad,@function
pad:\tpushq %rbp
\tmovq %rsp,%rbp
\tsubq $64,%rsp
\tmovq %rdi,-8(%rbp)
.Lp1:\txorl %edi,%edi
\tleave
\tret
.Lpad_end:\t.size pad,.-pad
\t.type twelve,@function
twelve:\tpushq %rbp
\tmovq %rsp,%rbp
\tsubq $64,%rsp
\tmovq %rdi,-16(%rbp)
\tmovss %xmm0,-8(%rbp)
.Lq1:\txorl %edi,%edi
\txorps %xmm0,%xmm0
\tleave
\tret
.Ltwelve_end:\t.size twelve,.-twelve
\t.type reuse,@function
reuse:\tpushq %rbp
\tmovq %rsp,%rbp
\tsubq $64,%rsp
\tmovq %rdi,-16(%rbp)
.Lr1:\txorl %edi,%edi
\tmovq %rsi,-8(%rbp)
.Lr2:\txorl %esi,%esi
\tleave
\tret
.Lreuse_end:\t.size reuse,.-reuse
\t.globl main
\t.type main,@function
main:\tpushq %rbp
\tmovq %rsp,%rbp
\tmovl $4321,%edi
\tcall pad
\tmovabsq $0x0000000700000005,%rdi
\tmovl $0x40200000,%eax
\tmovd %eax,%xmm0
\tcall twelve
\tmovl $11,%edi
\tmovl $22,%esi
\tcall reuse
\txorl %eax,%eax
\tpopq %rbp
\tret
.Lmain_end:\t.size main,.-main
'''
ABBREVIATIONS = section('.debug_abbrev') + '''.Lab:\t.byte 1,0x11,1,0x10,0x17,0x74,0x17
\t.uleb128 0x8c
\t.byte 0x17,0x11,1,0x12,6,0x13,5,0x25,8,3,8,0,0
\t.byte 2,0x24,0,0x3e,0xb,0xb,0xb,3,8,0,0
\t.byte 3,0x13,1,0xb,0xb,3,8,0,0
\t.byte 4,0xd,0,0x49,0x13,0x38,0xb,3,8,0,0
\t.byte 5,0x2e,1,0x55,0x23,0x40,0x18,3,8,0,0
\t.byte 6,5,0,0x49,0x13,2,0x22,3,8,0,0
\t.byte 0
'''


def build(split):
    """The program, linked. split: when a register is reused before the second store, each half has its own place."""
    lists = Lists()
    ref = lambda t: '\t.long .Lt_%s-.Lcu\n' % t
    member = lambda t, at, n: '\t.byte 4\n' + ref(t) + '\t.byte %d\n' % at + string(n)
    fn = lambda n, t, v, where: '\t.byte 5\n' + lists.rng(n, '.L%s_end' % n) + '\t.byte 1,0x9c\n' + string(n) + '\t.byte 6\n' + ref(t) + where + string(v) + '\t.byte 0\n'
    info = section('.debug_info') + '''.Lcu:\t.long .Le-.Ls
.Ls:\t.short 5
\t.byte 1,8
\t.long .Lab
\t.byte 1
\t.long .Lline,.Lrng_base,.Lloc_base
\t.quad .Ltext0
\t.long .Lmain_end-.Ltext0
\t.short 0x1d
    ''' + string('buster wavefront') + string('p.c')
    info += ''.join('.Lt_%s:\t.byte 2,%d,%d\n' % (n, e, z) + string(n) for n, e, z in (('int', 5, 4), ('long', 5, 8), ('float', 4, 4)))
    info += '.Lt_P:\t.byte 3,16\n' + string('P') + member('long', 8, 'b') + '\t.byte 0\n.Lt_Q:\t.byte 3,12\n' + string('Q') + member('int', 0, 'a') + member('int', 4, 'b') + member('float', 8, 'c') + '\t.byte 0\n'
    info += '.Lt_R:\t.byte 3,16\n' + string('R') + member('long', 0, 'a') + member('long', 8, 'b') + '\t.byte 0\n'
    info += fn('pad', 'P', 'p', lists.loc(('pad', '.Lp1', '0x93,8,0x55,0x93,8'), ('.Lp1', '.Lpad_end', slot(-32))))  # DW_OP_piece 8; DW_OP_reg5; DW_OP_piece 8
    info += fn('twelve', 'Q', 'q', lists.loc(('twelve', '.Lq1', '0x55,0x93,8,0x61,0x93,4'), ('.Lq1', '.Ltwelve_end', slot(-32))))
    halves = [('.Lr1', '.Lr2', slot(-32) + ',0x93,8,0x54,0x93,8')] if split else []  # DW_OP_fbreg, DW_OP_piece 8, DW_OP_reg4, DW_OP_piece 8
    info += fn('reuse', 'R', 'r', lists.loc(('reuse', '.Lr1' if split else '.Lr2', '0x55,0x93,8,0x54,0x93,8'), *halves, ('.Lr2', '.Lreuse_end', slot(-32)))) + '\t.byte 0\n.Le:\n'
    exe = path('structures-%d' % split)
    text = CODE + ABBREVIATIONS + info + lists.sections() + line_program('p.c', [('pad', 1, 1, 0)], '.Lmain_end') + NO_STACK
    must(['clang', '-no-pie', assemble(text, 'structures.o'), '-o', exe])
    return exe


WANT = ['4321'] * 6 + ['{a = 5, b = 7, c = 2.5}'] * 8 + ['{a = 11, b = 22}'] * 8
for title, split in (('a place for each half', True), ('planted fault: both halves in their registers until the second store', False)):
    exe = build(split)
    print('%s (--verify: %s)' % (title, run([DWARFDUMP, '--verify', exe]).splitlines()[-1]))
    steps = lambda n, v: ['-ex', 'p ' + v, '-ex', 'stepi'] * n
    gdb = run(['gdb', '-nx', '-batch', '-ex', 'set debuginfod enabled off', '-ex', 'break *pad', '-ex', 'break *twelve', '-ex', 'break *reuse', '-ex', 'run', *steps(6, 'p.b'),
               '-ex', 'continue', *steps(8, 'q'), '-ex', 'continue', *steps(8, 'r'), exe])
    steps = lambda n, v: ['-o', 'frame variable %s' % v, '-o', 'si'] * n
    lldb = run(['lldb', '-b', '-o', 'settings set target.skip-prologue false', '-o', 'b -n pad', '-o', 'b -n twelve', '-o', 'b -n reuse', '-o', 'run', *steps(6, 'p.b'), '-o', 'c', *steps(8, 'q'),
                '-o', 'c', *steps(8, 'r'), '-o', 'kill', exe])
    pieces = re.findall(r'^\(long\) p\.b = (\d+)|^\([QR]\) [qr] = (\(.*\)|\{[^}]*\})', lldb, re.M)
    read = {'gdb': re.findall(r'^\$\d+ = (.*)$', gdb, re.M), 'lldb': [a or '{' + ', '.join(re.findall(r'\w+ = [\d.]+', b)) + '}' for a, b in pieces]}
    for tool, values in read.items():
        wrong = [v for v, w in zip(values, WANT) if v != w]
        print('  %-4s reads %d of %d right%s' % (tool, sum(v == w for v, w in zip(values, WANT)), len(WANT), '; wrong: ' + ', '.join(wrong) if wrong else ''))
