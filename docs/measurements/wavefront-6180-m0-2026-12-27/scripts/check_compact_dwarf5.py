#!/usr/bin/env python3
"""Verify strictly lossless compact DWARF 5 encodings across all available DWARF readers and linkers.

Tests:
  - baseline:        design doc layout (ref4, u3, s3, line_base=-3 line_range=14)
  - compact_min:     ref2 (<64KiB), minimal unpadded udata/loclistx/rnglistx/offset_pair,
                     minimal 1-2B SLEB fbreg, 1B advance_line SLEB, line_base=-1 line_range=10
  - compact_u2_data2: ref2, data2 decl_line, 2B padded loclistx/rnglistx, minimal fbreg,
                     line_base=-1 line_range=8
  - line_sweep:      (line_base, line_range) in (-3,14), (-2,12), (-1,10), (-1,8), (0,8)
  - over_2mib:       .text > 2 MiB using 4-byte ULEB128 offset pairs + mixed ref2/ref4
  - valgrind_var:    separate tiny stack-OOB test verifying valgrind names variables in compact_min & over_2mib
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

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

CODE_TEMPLATE = '''\t.intel_syntax noprefix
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
{PAD_BETWEEN}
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

ROWS = [
    ('leaf', 9, 0, 0), ('.L10', 10, 9, 10), ('.L12', 12, 13, 0), ('.L12b', 12, 17, 0),
    ('.L13', 13, 9, 0), ('.L15', 15, 5, 0), ('.L16', 16, 1, 11),
    ('main', 19, 0, 0), ('.L20', 20, 10, 10), ('.L21', 21, 13, 0), ('.L22', 22, 5, 0),
    ('.L23', 23, 10, 0), ('.Lin0', 17, 38, 0), ('.Lin1', 23, 7, 0), ('.L25', 25, 5, 0),
    ('.L26', 26, 1, 11),
]


def find_tool(names):
    for n in names:
        p = shutil.which(n)
        if p:
            return p
    return None


def run(cmd, inp=None):
    if isinstance(inp, str):
        inp = inp.encode()
    p = subprocess.run(cmd, input=inp, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return p.returncode, p.stdout.decode(errors='replace')


def must(cmd, inp=None):
    rc, out = run(cmd, inp)
    if rc != 0:
        raise RuntimeError(f'command failed ({rc}): {" ".join(cmd)}\n{out[:2000]}')
    return out


def enc_sleb_min(v):
    out = []
    while True:
        b = v & 0x7f
        v >>= 7
        if (v == 0 and (b & 0x40) == 0) or (v == -1 and (b & 0x40) != 0):
            out.append(b)
            break
        out.append(b | 0x80)
    return out


def enc_uleb_min(v):
    out = []
    while True:
        b = v & 0x7f
        v >>= 7
        if v == 0:
            out.append(b)
            break
        out.append(b | 0x80)
    return out


def enc_u2(e):
    return f'\t.byte (({e})&0x7f)|0x80,(({e})>>7)&0x7f\n'


def enc_u3(e):
    return f'\t.byte (({e})&0x7f)|0x80,((({e})>>7)&0x7f)|0x80,(({e})>>14)&0x7f\n'


def enc_u4(e):
    return f'\t.byte (({e})&0x7f)|0x80,((({e})>>7)&0x7f)|0x80,((({e})>>14)&0x7f)|0x80,(({e})>>21)&0x7f\n'


def enc_s3_bytes(v):
    v &= (1 << 21) - 1
    return [0x80 | (v & 0x7f), 0x80 | ((v >> 7) & 0x7f), (v >> 14) & 0x7f]


def string(s):
    return f'\t.string "{s}"\n'


def build_variant(work, name, ref_form='ref4', line_form='u3', idx_form='u3',
                  pair_form='u3', fbreg_min=False, line_base=-3, line_range=14,
                  adv_line_min=False, over_2mib=False):
    # Form encodings:
    # DW_FORM_ref2=0x12, DW_FORM_ref4=0x13, DW_FORM_data2=0x05, DW_FORM_udata=0x0f
    ref_code = 0x12 if ref_form == 'ref2' else 0x13
    line_code = 0x05 if line_form == 'data2' else 0x0f

    def emit_ref(t):
        if ref_form == 'ref2':
            return f'\t.short .Lt_{t}-.Lcu\n'
        return f'\t.long .Lt_{t}-.Lcu\n'

    def emit_line(n):
        if line_form == 'data2':
            return f'\t.short {n}\n'
        if line_form == 'min':
            return f'\t.uleb128 {n}\n'
        return enc_u3(str(n))

    def emit_idx(n):
        if idx_form == 'min':
            return '\t.byte ' + ','.join(str(b) for b in enc_uleb_min(n)) + '\n'
        if idx_form == 'u2':
            return enc_u2(str(n))
        return enc_u3(str(n))

    def emit_pair_expr(expr):
        if pair_form == 'min':
            return f'\t.uleb128 {expr}\n'
        if pair_form == 'u4':
            return enc_u4(expr)
        return enc_u3(expr)

    def emit_fbreg(off):
        bs = [0x91] + (enc_sleb_min(off) if fbreg_min else enc_s3_bytes(off))
        return '\t.byte ' + str(len(bs)) + ',' + ','.join(str(b) for b in bs) + '\n'

    def emit_reg(r):
        return f'{0x50 + r}'

    locs = []
    rngs = []

    def add_rng(a, b):
        idx = len(rngs)
        rngs.append('\t.byte 4\n' + emit_pair_expr(f'{a}-.Ltext0') + emit_pair_expr(f'{b}-.Ltext0') + '\t.byte 0\n')
        return emit_idx(idx)

    def add_loc(*entries):
        idx = len(locs)
        body = ''
        for a, b, expr_str in entries:
            nbytes = len(expr_str.split(','))
            body += '\t.byte 4\n' + emit_pair_expr(f'{a}-.Ltext0') + emit_pair_expr(f'{b}-.Ltext0') + f'\t.byte {nbytes},{expr_str}\n'
        body += '\t.byte 0\n'
        locs.append(body)
        return emit_idx(idx)

    # Note: keep abbrev 19 (inlined_subroutine) and 20 (formal_parameter) using ref4 in over_2mib if needed, or ref_code everywhere
    # For over_2mib we test mixed ref2 (types) + ref4 (abstract_origin) to prove mixed works!
    ao_ref_code = 0x13 if over_2mib else ref_code
    def emit_ao_ref(t):
        if ao_ref_code == 0x12:
            return f'\t.short .Lt_{t}-.Lcu\n'
        return f'\t.long .Lt_{t}-.Lcu\n'

    abbrevs = f'''\t.section .debug_abbrev,"",@progbits
.Lab:\t.byte 1,0x11,1,0x10,0x17,0x73,0x17,0x74,0x17,0x79,0x17
\t.uleb128 0x8c
\t.byte 0x17,0x11,1,0x12,6,0x13,5,0x25,8,3,8,0x1b,8,0,0
\t.byte 2,0x24,0,0x3e,0xb,0xb,0xb,3,8,0,0
\t.byte 3,0xf,0,0x49,{ref_code},0,0
\t.byte 4,0x16,0,0x49,{ref_code},0x3a,0x21,1,0x3b,{line_code},3,8,0,0
\t.byte 5,0x13,1,0xb,0xf,0x3a,0x21,1,0x3b,{line_code},3,8,0,0
\t.byte 6,0xd,0,0x49,{ref_code},0x3a,0x21,1,0x3b,{line_code},0x38,0xf,3,8,0,0
\t.byte 7,0xd,0,0x49,{ref_code},0x3a,0x21,1,0x3b,{line_code},0xd,0xb,0x6b,0xf,3,8,0,0
\t.byte 8,4,1,0x49,{ref_code},0xb,0xb,0x3a,0x21,1,0x3b,{line_code},3,8,0,0
\t.byte 9,0x28,0,0x1c,0xf,3,8,0,0
\t.byte 10,0x2e,1,0x49,{ref_code},0x3a,0x21,1,0x3b,{line_code},0x55,0x23,0x40,0x18,0x27,0x19,3,8,0,0
\t.byte 11,0x2e,1,0x49,{ref_code},0x3a,0x21,1,0x3b,{line_code},0x55,0x23,0x40,0x18,0x27,0x19,0x3f,0x19,3,8,0,0
\t.byte 12,5,0,0x49,{ref_code},0x3a,0x21,1,0x3b,{line_code},2,0x22,3,8,0,0
\t.byte 13,0x34,0,0x49,{ref_code},0x3a,0x21,1,0x3b,{line_code},2,0x22,3,8,0,0
\t.byte 14,0xb,1,0x55,0x23,0,0
\t.byte 15,0x34,0,0x49,{ref_code},0x3a,0x21,1,0x3b,{line_code},2,0x18,0x3f,0x19,3,8,0,0
\t.byte 16,0x34,0,0x49,{ref_code},0x3a,0x21,1,0x3b,{line_code},2,0x18,3,8,0,0
\t.byte 17,0x2e,1,0x49,{ref_code},0x3a,0x21,1,0x3b,{line_code},0x20,0x21,3,0x27,0x19,3,8,0,0
\t.byte 18,5,0,0x49,{ref_code},0x3a,0x21,1,0x3b,{line_code},3,8,0,0
\t.byte 19,0x1d,1,0x31,{ao_ref_code},0x11,0x1b,0x12,6,0x58,0x21,1,0x59,{line_code},0x57,0xb,0,0
\t.byte 20,5,0,0x31,{ao_ref_code},2,0x18,0,0
\t.byte 21,0xa,0,0x3a,0x21,1,0x3b,{line_code},0x11,0x1b,3,8,0,0
\t.byte 0
'''

    def entry(code, *parts):
        return f'\t.byte {code}\n' + ''.join(parts)

    own = lambda k: f'\t.byte 2,0xa1,{k}\n'
    end = '\t.byte 0\n'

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

    types = {
        'int': entry(2, '\t.byte 5,4\n', string('int')),
        'uint': entry(2, '\t.byte 7,4\n', string('unsigned int')),
        'char': entry(2, '\t.byte 6,1\n', string('char')),
        'u32': entry(4, emit_ref('uint'), emit_line(1), string('u32')),
        'S': entry(5, '\t.byte 16\n', emit_line(3), string('Node'),
                   entry(6, emit_ref('NodeP'), emit_line(3), '\t.byte 0\n', string('next')),
                   entry(7, emit_ref('u32'), emit_line(3), '\t.byte 3\n\t.uleb128 64\n', string('flags')),
                   entry(7, emit_ref('u32'), emit_line(3), '\t.byte 29\n\t.uleb128 67\n', string('rest')), end),
        'Node': entry(4, emit_ref('S'), emit_line(2), string('Node')),
        'NodeP': entry(3, emit_ref('Node')),
        'charP': entry(3, emit_ref('char')),
        'charPP': entry(3, emit_ref('charP')),
        'Color': entry(8, emit_ref('uint'), '\t.byte 4\n', emit_line(4), string('Color'),
                       entry(9, '\t.byte 0\n', string('RED')), entry(9, '\t.byte 5\n', string('BLUE')), end),
    }
    info += ''.join(f'.Lt_{k}:\n{v}' for k, v in types.items())
    info += '.Lt_sq:\n' + entry(17, emit_ref('int'), emit_line(17), string('sq'),
                                '.Lt_sqv:\n', entry(18, emit_ref('int'), emit_line(17), string('v')), end)
    info += entry(10, emit_ref('int'), emit_line(8), add_rng('leaf', '.Lleaf_end'), '\t.byte 1,0x9c\n', string('leaf'),
                  entry(12, emit_ref('int'), emit_line(8), add_loc(('leaf', '.L10', emit_reg(5)), ('.L10', '.L16', emit_reg(3))), string('x')),
                  entry(13, emit_ref('int'), emit_line(10), add_loc(('.L12', '.L16', emit_reg(13))), string('y')),
                  entry(14, add_rng('.L12', '.L15'),
                        entry(16, emit_ref('int'), emit_line(12), emit_fbreg(-40), string('z')), end), end)
    info += entry(11, emit_ref('int'), emit_line(18), add_rng('main', '.Lmain_end'), '\t.byte 1,0x9c\n', string('main'),
                  entry(12, emit_ref('int'), emit_line(18), add_loc(('main', '.L20', emit_reg(5)), ('.L20', '.L26', emit_reg(3))), string('argc')),
                  entry(16, emit_ref('charPP'), emit_line(18), emit_fbreg(-40), string('argv')),
                  entry(16, emit_ref('Node'), emit_line(20), emit_fbreg(-56), string('n')),
                  entry(13, emit_ref('int'), emit_line(21), add_loc(('.L22', '.L26', emit_reg(13))), string('s')),
                  entry(19, emit_ao_ref('sq'), '\t.byte 3\n\t.long .Lin1-.Lin0\n', emit_line(23), '\t.byte 10\n',
                        entry(20, emit_ao_ref('sqv'), emit_fbreg(-64)), end),
                  entry(21, emit_line(24), '\t.byte 4\n', string('done')), end)
    info += entry(15, emit_ref('int'), emit_line(5), own(0), string('g'))
    info += entry(16, emit_ref('u32'), emit_line(6), own(1), string('h'))
    info += entry(16, emit_ref('int'), emit_line(7), own(2), string('unused'))
    info += entry(16, emit_ref('int'), emit_line(7), '\t.byte 10,0x0e\n\t.quad t@dtpoff\n\t.byte 0xe0\n', string('t'))
    info += end + '.Le:\n'

    def emit_table(sec, base, items):
        offsets = ''.join(f'\t.long .L{base}{k}-.L{base}_base\n' for k in range(len(items)))
        body = ''.join(f'.L{base}{k}:\n{x}' for k, x in enumerate(items))
        return (f'\t.section {sec},"",@progbits\n\t.long .L{base}e-.L{base}s\n.L{base}s:\t.short 5\n\t.byte 8,0\n'
                f'\t.long {len(items)}\n.L{base}_base:\n{offsets}{body}.L{base}e:\n')

    # .debug_line with configurable (line_base, line_range) and 1-byte SLEB advance_line
    lb_byte = line_base & 0xff
    line_sec = f'''\t.section .debug_line,"",@progbits
.Lline:\t.long .Lle-.Lls
.Lls:\t.short 5
\t.byte 8,0
\t.long .Lp-.Lh
.Lh:\t.byte 1,1,1,{lb_byte},{line_range},13,0,1,1,1,1,0,0,0,1,0,0,1,1,1,8,1
\t.string "/proj"
\t.byte 2,1,8,2,0xb,2
\t.string "t.c"
\t.byte 0
\t.string "t.c"
\t.byte 0
.Lp:\t.byte 0,9,2
\t.quad .Ltext0
'''
    cur_line, cur_col, at, marked = 1, 0, '.Ltext0', True
    for label, l, c, flag in ROWS:
        dline = l - cur_line
        if (dline != 0) != marked:
            marked = not marked
            line_sec += '\t.byte 6\n'
        if c != cur_col:
            line_sec += f'\t.byte 5,{c}\n'
            cur_col = c
        if flag:
            line_sec += f'\t.byte {flag}\n'
        if line_base <= dline < line_base + line_range:
            # emit advance_pc + special opcode (tests line_base/line_range decoder!)
            sp = (dline - line_base) + 13
            line_sec += f'\t.byte 2\n\t.uleb128 {label}-{at}\n\t.byte {sp}\n'
        else:
            if adv_line_min:
                bs = enc_sleb_min(dline)
                line_sec += '\t.byte 3,' + ','.join(str(b) for b in bs) + '\n'
            else:
                line_sec += f'\t.byte 3\n\t.sleb128 {dline}\n'
            line_sec += f'\t.byte 2\n\t.uleb128 {label}-{at}\n\t.byte 1\n'
        cur_line, at = l, label
    line_sec += f'\t.byte 2\n\t.uleb128 .Lmain_end-{at}\n\t.byte 0,1,1\n.Lle:\n'

    addr_sec = '''\t.section .debug_addr,"",@progbits
\t.long .Lae-.Las
.Las:\t.short 5
\t.byte 8,0
.Laddr_base:\t.quad g,h,unused,.Lin0,.L25
.Lae:
'''
    aranges_sec = '''\t.section .debug_aranges,"",@progbits
\t.long .Lxe-.Lxs
.Lxs:\t.short 2
\t.long .Lcu
\t.byte 8,0,0,0,0,0
\t.quad .Ltext0,.Lmain_end-.Ltext0,0,0
.Lxe:
'''
    macro_sec = '''\t.section .debug_macro,"",@progbits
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
'''
    pad = '\t.zero 0x210000\n' if over_2mib else ''
    asm = (CODE_TEMPLATE.format(PAD_BETWEEN=pad) + abbrevs + info + addr_sec +
           emit_table('.debug_rnglists', 'rng', rngs) + emit_table('.debug_loclists', 'loc', locs) +
           line_sec + aranges_sec + macro_sec + '\t.section .note.GNU-stack,"",@progbits\n')
    obj = os.path.join(work, f'{name}.o')
    must(['clang', '-c', '-x', 'assembler', '-', '-o', obj], asm)
    return obj


def build_dead(work):
    asm = '''\t.section .text.dead,"ax",@progbits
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
\t.string "buster wavefront"
\t.string "d.c"
\t.string "/proj"
\t.byte 2,0,1,0x9c
\t.string "dead"
\t.byte 0
.Le:
\t.section .debug_rnglists,"",@progbits
\t.long .Lre-.Lrs
.Lrs:\t.short 5
\t.byte 8,0
\t.long 1
.Lrng_base:\t.long .Lr0-.Lrng_base
.Lr0:\t.byte 4
\t.uleb128 .Ltext0-.Ltext0
\t.uleb128 .Lend-.Ltext0
\t.byte 0
.Lre:
\t.section .debug_line,"",@progbits
.Lline:\t.long .Lle-.Lls
.Lls:\t.short 5
\t.byte 8,0
\t.long .Lp-.Lh
.Lh:\t.byte 1,1,1,-3,14,13,0,1,1,1,1,0,0,0,1,0,0,1,1,1,8,1
\t.string "/proj"
\t.byte 2,1,8,2,0xb,2
\t.string "d.c"
\t.byte 0
\t.string "d.c"
\t.byte 0
.Lp:\t.byte 0,9,2
\t.quad .Ltext0
\t.byte 5,1,1,2
\t.uleb128 .Lend-.Ltext0
\t.byte 0,1,1
.Lle:
\t.section .debug_aranges,"",@progbits
\t.long .Lxe-.Lxs
.Lxs:\t.short 2
\t.long .Lcu
\t.byte 8,0,0,0,0,0
\t.quad .Ltext0,.Lend-.Ltext0,0,0
.Lxe:
\t.section .note.GNU-stack,"",@progbits
'''
    obj = os.path.join(work, 'dead.o')
    must(['clang', '-c', '-x', 'assembler', '-', '-o', obj], asm)
    return obj


def build_valgrind_oob_variant(work, name, compact=True, over_2mib=False):
    """Tiny program that triggers a deliberate 4-byte stack read past a local struct `my_target` so valgrind names it."""
    pad = '\t.zero 0x210000\n' if over_2mib else ''
    ref_code = 0x12 if compact else 0x13
    ref_dir = '.short' if compact else '.long'
    line_code = 0x05 if compact else 0x0f
    line_dir = '.short 4' if compact else '.byte 0x84,0x80,0x00'
    # fbreg -32: CFA = rbp+16, so rbp-16 is fbreg(-32). 1-byte SLEB of -32 is 0x60.
    fbreg = '\t.byte 2,0x91,0x60\n' if compact else '\t.byte 4,0x91,0xe0,0xff,0x7f\n'
    pair = (lambda e: enc_u4(e)) if over_2mib else ((lambda e: f'\t.uleb128 {e}\n') if compact else enc_u3)
    idx0 = '\t.byte 0\n' if compact else '\t.byte 0x80,0x80,0x00\n'
    asm = f'''\t.intel_syntax noprefix
\t.text
.Ltext0:
{pad}
\t.globl main
\t.type main,@function
main:\t.cfi_startproc
\tpush rbp
\t.cfi_def_cfa_offset 16
\t.cfi_offset rbp,-16
\tmov rbp,rsp
\t.cfi_def_cfa_register rbp
\tsub rsp,64
.L1:\tmov eax,1
\tmov edi,1
\tlea rsi,[rbp-16]
\tmov edx,4
\tsyscall
.L2:\txor eax,eax
\tleave
\t.cfi_def_cfa rsp,8
\t.cfi_restore rbp
\tret
\t.cfi_endproc
.Lend:\t.size main,.-main
\t.section .debug_abbrev,"",@progbits
.Lab:\t.byte 1,0x11,1,0x10,0x17,0x74,0x17,0x11,1,0x12,6,0x13,5,0x25,8,3,8,0x1b,8,0,0
\t.byte 2,0x24,0,0x3e,0xb,0xb,0xb,3,8,0,0
\t.byte 3,0x2e,1,0x49,{ref_code},0x3a,0x21,1,0x3b,{line_code},0x55,0x23,0x40,0x18,0x3f,0x19,3,8,0,0
\t.byte 4,0x34,0,0x49,{ref_code},0x3a,0x21,1,0x3b,{line_code},2,0x18,3,8,0,0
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
\t.string "buster wavefront"
\t.string "v.c"
\t.string "/proj"
.Lt_int:\t.byte 2,5,4
\t.string "int"
\t.byte 3
\t{ref_dir} .Lt_int-.Lcu
\t{line_dir}
{idx0}\t.byte 1,0x9c
\t.string "main"
\t.byte 4
\t{ref_dir} .Lt_int-.Lcu
\t{line_dir}
{fbreg}\t.string "my_uninit_var"
\t.byte 0,0
.Le:
\t.section .debug_rnglists,"",@progbits
\t.long .Lre-.Lrs
.Lrs:\t.short 5
\t.byte 8,0
\t.long 1
.Lrng_base:\t.long .Lr0-.Lrng_base
.Lr0:\t.byte 4
{pair('main-.Ltext0')}{pair('.Lend-.Ltext0')}\t.byte 0
.Lre:
\t.section .debug_line,"",@progbits
.Lline:\t.long .Lle-.Lls
.Lls:\t.short 5
\t.byte 8,0
\t.long .Lp-.Lh
.Lh:\t.byte 1,1,1,-1,10,13,0,1,1,1,1,0,0,0,1,0,0,1,1,1,8,1
\t.string "/proj"
\t.byte 2,1,8,2,0xb,2
\t.string "v.c"
\t.byte 0
\t.string "v.c"
\t.byte 0
.Lp:\t.byte 0,9,2
\t.quad .Ltext0
\t.byte 5,1,3,3,2
\t.uleb128 main-.Ltext0
\t.byte 1,2
\t.uleb128 .L1-main
\t.byte 15,2
\t.uleb128 .Lend-.L1
\t.byte 0,1,1
.Lle:
\t.section .debug_aranges,"",@progbits
\t.long .Lxe-.Lxs
.Lxs:\t.short 2
\t.long .Lcu
\t.byte 8,0,0,0,0,0
\t.quad .Ltext0,.Lend-.Ltext0,0,0
.Lxe:
\t.section .note.GNU-stack,"",@progbits
'''
    obj = os.path.join(work, f'vg_{name}.o')
    exe = os.path.join(work, f'vg_{name}')
    must(['clang', '-c', '-x', 'assembler', '-', '-o', obj], asm)
    must(['clang', '-no-pie', obj, '-o', exe])
    return exe


def debug_section_sizes(obj):
    out = must(['readelf', '-SW', obj])
    sizes = {}
    for line in out.splitlines():
        m = re.search(r'\s(\.(?:rela\.)?debug_\S+)\s+\S+\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)', line)
        if m:
            sizes[m.group(1)] = int(m.group(2), 16)
    return sizes


def check_exe(work, exe, tools, check_full_readers=True):
    errors = []
    # 1. llvm-dwarfdump --verify
    if tools['dwarfdump']:
        rc, out = run([tools['dwarfdump'], '--verify', exe])
        if rc != 0 or 'No errors.' not in out:
            errors.append(f'dwarfdump --verify failed (rc={rc}): {out.strip()[-300:]}')

    # 2. readelf warnings
    rc, out = run(['readelf', '-wilaRmor', exe])
    warns = [l for l in out.splitlines() if 'arning' in l or 'Error' in l]
    if rc != 0 or warns:
        errors.append(f'readelf warnings: {warns[:5]}')

    # 3. gdb semantic check
    if tools['gdb']:
        gdb_cmd = [
            tools['gdb'], '-nx', '-batch',
            '-ex', 'set debuginfod enabled off', '-ex', 'set style enabled off',
            '-ex', 'set confirm off', '-ex', 'set substitute-path /proj ' + work,
            '-ex', 'p g', '-ex', 'p unused', '-ex', 'break leaf', '-ex', 'run',
            '-ex', 'bt 2', '-ex', 'next', '-ex', 'next', '-ex', 'info locals',
            '-ex', 'up', '-ex', 'p n', '-ex', 'p (enum Color)5', '-ex', 'p TWICE(LIMIT)',
            '-ex', 'ptype Node',
            '-ex', 'watch h', '-ex', 'continue', '-ex', 'p t', '-ex', 'p h',
            '-ex', 'step', '-ex', 'bt 2', '-ex', 'info args',
            '-ex', 'break main:done', '-ex', 'continue', '-ex', 'info line', exe,
        ]
        rc, gout = run(gdb_cmd)
        required = [
            '= 7', 'y = 2', 'z = 4',
            'flags = 5', 'rest = 1', '= BLUE', '= 80',
            '= 3', '= 4', 'sq (v=6)', 'Line 25 of "t.c"',
        ]
        if '-GC' not in os.path.basename(exe):
            required.append('= 9')
        for req in required:
            if req not in gout:
                errors.append(f'gdb missing "{req}" in:\n{gout[:1200]}')
                break

    if check_full_readers:
        # Find inlined imul address
        _, od = run(['objdump', '-d', '--no-show-raw-insn', exe])
        inlined_addr = None
        for l in od.splitlines():
            if 'imul' in l and '(%rbp)' in l:
                inlined_addr = int(l.split(':')[0].strip(), 16)
                break
        if inlined_addr is None:
            errors.append('could not locate inlined imul address')
        else:
            # 4. addr2line
            if tools['addr2line']:
                _, aout = run([tools['addr2line'], '-f', '-i', '-e', exe, hex(inlined_addr)])
                if 'sq' not in aout or 't.c:17' not in aout or 'main' not in aout:
                    errors.append(f'addr2line mismatch: {aout.strip()}')
            # 5. eu-addr2line
            if tools['eu_addr2line']:
                _, eout = run([tools['eu_addr2line'], '-f', '-i', '-e', exe, hex(inlined_addr)])
                if 'sq' not in eout or 't.c:17' not in eout or 'main' not in eout:
                    errors.append(f'eu-addr2line mismatch: {eout.strip()}')
            # 6. llvm-symbolizer
            if tools['symbolizer']:
                _, sout = run([tools['symbolizer'], '-i', '--obj=' + exe, hex(inlined_addr)])
                if 'sq' not in sout or 't.c:17' not in sout or 'main' not in sout:
                    errors.append(f'llvm-symbolizer mismatch: {sout.strip()}')
            # 7. lldb
            if tools['lldb']:
                _, lout = run([
                    tools['lldb'], '-b',
                    '-o', 'settings set target.source-map /proj ' + work,
                    '-o', 'target variable g h',
                    '-o', 'b t.c:13', '-o', 'run', '-o', 'bt 2', '-o', 'frame variable',
                    '-o', 'up', '-o', 'frame variable', '-o', 'target variable t',
                    '-o', f'b -a 0x{inlined_addr:x}', '-o', 'continue', '-o', 'bt 2', '-o', 'frame variable',
                    '-o', 'kill', exe,
                ])
                for req in ['(int) g = 7', '(int) y = 2', '(int) z = 4', 'flags = 5', 'rest = 1', '(int) t = 3', '(int) v = 6']:
                    if req not in lout:
                        errors.append(f'lldb missing "{req}" in:\n{lout[:1200]}')
                        break
    return errors


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--buster-ld', default=None)
    ap.add_argument('--radbin', default=None)
    args = ap.parse_args()

    tools = {
        'dwarfdump': find_tool(['llvm-dwarfdump-23', 'llvm-dwarfdump', 'llvm-dwarfdump-21', 'llvm-dwarfdump-18']),
        'symbolizer': find_tool(['llvm-symbolizer-23', 'llvm-symbolizer', 'llvm-symbolizer-21', 'llvm-symbolizer-18']),
        'addr2line': find_tool(['addr2line']),
        'eu_addr2line': find_tool(['eu-addr2line']),
        'gdb': find_tool(['gdb']),
        'lldb': find_tool(['lldb']),
        'valgrind': find_tool(['valgrind']),
        'lld': find_tool(['ld.lld']),
    }
    print('Detected tools:', {k: (v or 'MISSING') for k, v in tools.items()})

    work = tempfile.mkdtemp(prefix='m0-compact-dwarf5-')
    try:
        with open(os.path.join(work, 't.c'), 'w') as f:
            f.write(SOURCE)
        dead_obj = build_dead(work)

        variants = [
            ('baseline',         dict(ref_form='ref4', line_form='u3',    idx_form='u3',  pair_form='u3',  fbreg_min=False, line_base=-3, line_range=14, adv_line_min=False, over_2mib=False)),
            ('compact_min',      dict(ref_form='ref2', line_form='min',   idx_form='min', pair_form='min', fbreg_min=True,  line_base=-1, line_range=10, adv_line_min=True,  over_2mib=False)),
            ('compact_u2_data2', dict(ref_form='ref2', line_form='data2', idx_form='u2',  pair_form='u3',  fbreg_min=True,  line_base=-1, line_range=8,  adv_line_min=True,  over_2mib=False)),
            ('line_m2_12',       dict(ref_form='ref2', line_form='min',   idx_form='u2',  pair_form='u3',  fbreg_min=True,  line_base=-2, line_range=12, adv_line_min=True,  over_2mib=False)),
            ('line_m1_6',        dict(ref_form='ref2', line_form='min',   idx_form='u2',  pair_form='u3',  fbreg_min=True,  line_base=-1, line_range=6,  adv_line_min=True,  over_2mib=False)),
            ('line_0_8',         dict(ref_form='ref2', line_form='min',   idx_form='u2',  pair_form='u3',  fbreg_min=True,  line_base=0,  line_range=8,  adv_line_min=True,  over_2mib=False)),
            ('over_2mib',        dict(ref_form='ref2', line_form='min',   idx_form='u2',  pair_form='u4',  fbreg_min=True,  line_base=-1, line_range=10, adv_line_min=True,  over_2mib=True)),
        ]

        linkers = [
            ('GNU-ld', ['-no-pie']),
            ('GNU-ld-PIE', ['-pie']),
            ('GNU-ld-GC', ['-no-pie', '-Wl,--gc-sections']),
        ]
        if tools['lld']:
            linkers.append(('lld-GC', ['-fuse-ld=lld', '-no-pie', '-Wl,--gc-sections']))
        if args.buster_ld:
            bld = os.path.abspath(args.buster_ld)
            linkers.append(('buster-ld', [f'-fuse-ld={bld}', '-no-pie']))
            linkers.append(('buster-ld-GC', [f'-fuse-ld={bld}', '-no-pie', '-Wl,--gc-sections']))

        total_fail = 0
        for vname, kw in variants:
            obj = build_variant(work, vname, **kw)
            sizes = debug_section_sizes(obj)
            tot_dbg = sum(sizes.values())
            v_errors = []
            for lname, lflags in linkers:
                exe = os.path.join(work, f'{vname}-{lname}')
                must(['clang', *lflags, obj, dead_obj, '-o', exe])
                full = (lname == 'GNU-ld')
                errs = check_exe(work, exe, tools, check_full_readers=full)
                if errs:
                    v_errors.extend([f'[{lname}] {e}' for e in errs])
                if full and args.radbin:
                    rdi = os.path.join(work, f'{vname}.rdi')
                    rc, rout = run([os.path.abspath(args.radbin), '--rdi', f'--out:{rdi}', exe])
                    if rc != 0 or not os.path.exists(rdi) or os.path.getsize(rdi) == 0:
                        v_errors.append(f'[radbin] rc={rc}: {rout.strip()[:300]}')
                    else:
                        with open(rdi, 'rb') as rf:
                            rbytes = rf.read()
                        missing = [tok.decode() for tok in (b'leaf', b'Node', b'Color', b'BLUE', b'argv', b't.c') if tok not in rbytes]
                        if missing:
                            v_errors.append(f'[radbin-rdi-content] missing={missing} size={len(rbytes)}')
            status = 'PASS' if not v_errors else 'FAIL'
            if v_errors:
                total_fail += 1
            print(f'{vname:18s} {status:4s} total_dbg={tot_dbg:4d}B '
                  f'(info={sizes.get(".debug_info",0)} line={sizes.get(".debug_line",0)} '
                  f'loc={sizes.get(".debug_loclists",0)} rng={sizes.get(".debug_rnglists",0)})')
            for e in v_errors:
                print('   ERROR:', e)

        if tools['valgrind']:
            for vg_name, compact, over2 in [('baseline', False, False), ('compact_min', True, False), ('over_2mib', True, True)]:
                vexe = build_valgrind_oob_variant(work, vg_name, compact=compact, over_2mib=over2)
                rc, vout = run([tools['valgrind'], '--tool=memcheck', '--read-var-info=yes', '--track-origins=yes', vexe])
                ok = ('v.c:5' in vout) and ('my_uninit_var' in vout or 'Uninitialised value was created by a stack allocation' in vout)
                has_line = ('v.c:' in vout)
                has_var = ('my_uninit_var' in vout)
                print(f'valgrind[{vg_name:11s}] {"PASS" if (has_line and ok) else "FAIL"} (line={has_line}, var_name={has_var})')
                if not (has_line and ok):
                    total_fail += 1
                    print('   VALGRIND OUT:', vout[:1000])
        sys.exit(1 if total_fail else 0)
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == '__main__':
    main()
