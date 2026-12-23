# Three layouts that were tried and dropped, each beside the design's choice, and what the reader that breaks says.
#   python3 -I dropped.py
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import DWARFDUMP, assemble, must, path, run
from dwarf import NO_STACK, Lists, addresses, line_program, reg, section, slot, string, u3

CODE = '''\t.text
.Ltext0:\t.globl main
\t.type main,@function
main:\t.cfi_startproc
\tpushq %rbp
\t.cfi_def_cfa_offset 16
\t.cfi_offset %rbp,-16
\tmovq %rsp,%rbp
\t.cfi_def_cfa_register %rbp
.Lm1:\tmovl $42,-8(%rbp)
.Lm2:\tmovl $1,g(%rip)
.Lm3:\txorl %eax,%eax
\tleave
\t.cfi_def_cfa %rsp,8
\t.cfi_restore %rbp
\tret
\t.cfi_endproc
.Lmain_end:\t.size main,.-main
\t.data
.Ldata0:\t.zero 12
\t.type g,@object
\t.size g,4
g:\t.long 7
'''


def build(name, global_by_offset=False, frame_base_list=False, strings_first=False):
    lists = Lists()
    ref = '\t.long .Lt_int-.Lcu\n'
    strings = string('buster wavefront') + string('d.c') + string('/proj')
    bases = '\t.long .Lline,.Laddr_base,.Lrng_base%s\n\t.quad .Ltext0\n\t.long .Lmain_end-.Ltext0\n\t.short 0x1d\n' % (',.Lloc_base' if frame_base_list else '')
    unit = strings + bases if strings_first else bases + strings
    # the frame base: the canonical frame address, or rbp from the prologue's end on
    frame = lists.loc(('.Lm1', '.Lm3', reg(6))) if frame_base_list else '\t.byte 1,0x9c\n'
    local = '\t.byte 4,%s\n' % (slot(-8) if frame_base_list else slot(-24))
    where = '\t.byte 4,0xa1,0,0x23,12\n' if global_by_offset else '\t.byte 2,0xa1,0\n'  # DW_OP_addrx 0, DW_OP_plus_uconst 12
    info = section('.debug_info') + '.Lcu:\t.long .Le-.Ls\n.Ls:\t.short 5\n\t.byte 1,8\n\t.long .Lab\n\t.byte 1\n' + unit + '.Lt_int:\t.byte 2,5,4\n' + string('int')
    info += '\t.byte 5\n' + ref + lists.rng('main', '.Lmain_end') + frame + string('main') + '\t.byte 6\n' + ref + local + string('v') + '\t.byte 0\n'
    info += '\t.byte 7\n' + ref + where + string('g') + '\t.byte 0\n.Le:\n'
    fields = '0x10,0x17,0x73,0x17,0x74,0x17' + ('\n\t.uleb128 0x8c\n\t.byte 0x17' if frame_base_list else '') + ',0x11,1,0x12,6,0x13,5'
    names = '0x25,8,3,8,0x1b,8'
    abbreviations = section('.debug_abbrev') + '.Lab:\t.byte 1,0x11,1,%s,%s,0,0\n' % ((names, fields) if strings_first else (fields, names))
    abbreviations += '\t.byte 2,0x24,0,0x3e,0xb,0xb,0xb,3,8,0,0\n\t.byte 5,0x2e,1,0x49,0x13,0x55,0x23,0x40,%s,3,8,0,0\n' % ('0x22' if frame_base_list else '0x18')
    abbreviations += '\t.byte 6,0x34,0,0x49,0x13,2,0x18,3,8,0,0\n\t.byte 7,0x34,0,0x49,0x13,2,0x18,3,8,0,0\n\t.byte 0\n'
    rows = [('main', 1, 1, 0), ('.Lm1', 2, 5, 10), ('.Lm2', 3, 5, 0), ('.Lm3', 4, 1, 11)]
    text = CODE + abbreviations + info + addresses(['.Ldata0' if global_by_offset else 'g']) + lists.sections() + line_program('d.c', rows, '.Lmain_end') + NO_STACK
    exe = path(name)
    must(['clang', '-no-pie', assemble(text, name + '.o'), '-o', exe])
    return exe, run([DWARFDUMP, '--verify', exe]).splitlines()[-1]


GDB = ['gdb', '-nx', '-batch', '-ex', 'set debuginfod enabled off']
for title, option in (("a global's place as one address and an offset, so that a section needs one relocation", 'global_by_offset'),
                      ('a frame base given as a location list, so that the slots of a function are valid in its body only', 'frame_base_list'),
                      ("the unit's strings before its fixed-size fields", 'strings_first')):
    print('== %s' % title)
    for dropped in (False, True):
        exe, verified = build('%s-%d' % (option, dropped), **{option: dropped})
        if option == 'global_by_offset':
            said = re.search(r'^Symbol "g".*$', run([*GDB, '-ex', 'info address g', exe]), re.M).group(0)
        elif option == 'frame_base_list':
            out = run(['lldb', '-b', '-o', 'b -n main', '-o', 'run', '-o', 'thread step-inst', '-o', 'frame variable v', '-o', 'kill', exe])
            said = 'lldb: ' + (re.search(r'^(\(int\) v = .*|error: .*)$', out.split('frame variable v', 1)[1], re.M) or ['no answer'])[0]
        else:
            out = run(['readelf', '-wi', exe])
            said = 'readelf: ' + '; '.join([l.strip() for l in out.splitlines() if 'arning' in l] or [re.sub(r'\s+', ' ', l).strip() for l in out.splitlines() if 'DW_AT_ranges' in l])
        print('  %-12s (--verify: %s) %s' % ('dropped' if dropped else 'the design', verified, said))
