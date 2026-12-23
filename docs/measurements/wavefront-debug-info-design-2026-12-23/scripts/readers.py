# What addr2line, objdump, perf, valgrind, elfutils and LLVM read from the design's layout, for five ways to say where
# functions and inlined calls are; and whether perf can unwind from a `ret` with and without the design's restore rows.
#   python3 -I readers.py
import collections
import os
import re
import shutil
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import DWARFDUMP, SYMBOLIZER, assemble, must, path, run
from dwarf import NO_STACK, Lists, addresses, aranges, line_program, reg, section, slot, string, u3, u4

PERF = os.environ.get('PERF') or next((p for d in ('/usr/lib/linux-tools',) if os.path.isdir(d) for p in [os.path.join(d, v, 'perf') for v in sorted(os.listdir(d))] if os.path.exists(p)), None) or shutil.which('perf')
SOURCE = '''#include <stdlib.h>
#include <unistd.h>
static inline int sq(int v) { return v * v; } static inline int peek(int *p) { return p[1]; }
int *cell;
int step(int v)
{
    return sq(v) + 1;
}
int work(int n)
{
    int s = 0;
    for (int i = 0; i < n; i += 1)
        s += step(i);
    return s;
}
int check(int *p)
{
    int big[4];
    if (*p)
        s = 1;
    write(1, &big[1], 4);
    return peek(p);
}
int main(int argc, char **argv)
{
    cell = malloc(4);
    int r = check(cell);
    return work(argc > 1 ? 400000000 : 1000) + r == 1;
}
'''
PROLOGUE = '\tpush rbp\n\t.cfi_def_cfa_offset 16\n\t.cfi_offset rbp,-16\n\tmov rbp,rsp\n\t.cfi_def_cfa_register rbp\n\tpush rbx\n\t.cfi_offset rbx,-24\n'


def code(restores):
    leave = '\tmov rbx,qword ptr [rbp-8]\n\tleave\n\t.cfi_def_cfa rsp,8\n' + ('\t.cfi_restore rbp\n\t.cfi_restore rbx\n' if restores else '') + '%s\tret\n'
    body = {
        'step': PROLOGUE + '''\tsub rsp,264
\tmovsxd rbx,edi
.Ls1:\tmov dword ptr [rbp-16],ebx
.Li0:\tmov eax,dword ptr [rbp-16]
\timul eax,dword ptr [rbp-16]
.Li1:\tadd eax,1
\tjmp .Ls2
.Ls2:''' + leave % '\t.globl step_ret\nstep_ret:',
        'work': PROLOGUE + '''\tpush r13
\tpush r14
\t.cfi_offset r13,-32
\t.cfi_offset r14,-40
\tsub rsp,264
\tmovsxd rbx,edi
.Lw1:\tmov r13d,0
.Lw2:\tmov r14d,0
.Lw3:\tcmp r14d,ebx
\tjge .Lw6
.Lw4:\tmov edi,r14d
\tcall step
\tadd r13d,eax
.Lw5:\tadd r14d,1
\tjmp .Lw3
.Lw6:\tmov eax,r13d
\tjmp .Lw7
.Lw7:\tmov r14,qword ptr [rbp-24]
\tmov r13,qword ptr [rbp-16]
''' + leave % '',
        'check': PROLOGUE + '''\tsub rsp,264
\tmovsxd rbx,edi
\tmov rbx,rdi
.Lc1:\tmov eax,dword ptr [rbx]
\ttest eax,eax
\tje .Lc3
.Lc2:\tnop
.Lc3:\tmov edi,1
\tlea rsi,[rbp-28]
\tmov edx,4
\tcall write@plt
.Lc4:\tmov eax,dword ptr [rbx+4]
.Lc6:\tjmp .Lc5
.Lc5:''' + leave % '',
        'main': PROLOGUE + '''\tsub rsp,264
\tmovsxd rbx,edi
.Lm1:\tmov edi,4
\tcall malloc@plt
\tmov qword ptr [rip+cell],rax
.Lm2:\tmov rdi,qword ptr [rip+cell]
\tcall check
\tmov dword ptr [rbp-16],eax
.Lm3:\tmov edi,1000
\tcmp ebx,1
\tjle .Lm4
\tmov edi,400000000
.Lm4:\tcall work
\tadd eax,dword ptr [rbp-16]
\tcmp eax,1
\tsete al
\tmovzx eax,al
\tjmp .Lm5
.Lm5:''' + leave % '',
    }
    text = '\t.intel_syntax noprefix\n\t.text\n.Ltext0:\n'
    for name, b in body.items():
        text += '\t.globl %s\n\t.type %s,@function\n%s:\t.cfi_startproc\n%s\t.cfi_endproc\n.L%s_end:\t.size %s,.-%s\n' % (name, name, name, b, name, name, name)
    return text + '\t.att_syntax\n\t.globl cell\n\t.comm cell,8,8\n'


# How a range is given: the design's numbered list of offset pairs; its own address as a relocated value or as a slot of
# .debug_addr; or a relocated offset to the same list.
# In a unit with over 2 MiB of text, later functions either count from an address slot of their own or need four bytes.
FORMS = {'offset pair': '0x55,0x23', 'offset pair from its own base': '0x55,0x23', 'offset pair in four bytes': '0x55,0x23', 'own address': '0x11,1,0x12,6', 'own slot': '0x11,0x1b,0x12,6', 'list offset': '0x55,0x17'}


def build(function_form, inline_form, restores=True, with_aranges=False):
    slots, later = ['cell'], ()
    if function_form == 'offset pair from its own base':  # every function but the first
        slots.append('work')
        later = {'work', 'check', 'main'} | {'.L%s%d' % (f, k) for f in 'wcm' for k in range(1, 8)}
    lists = Lists(later, 'work', 1, u4 if function_form == 'offset pair in four bytes' else u3)

    def where(form, a, b):
        if form.startswith('offset pair'):
            return lists.rng(a, b)
        if form == 'own address':
            return '\t.quad %s\n\t.long %s-%s\n' % (a, b, a)
        if form == 'own slot':
            slots.append(a)
            return '\t.byte %d\n\t.long %s-%s\n' % (len(slots) - 1, b, a)
        lists.rng(a, b)
        return '\t.long .Lrng%d\n' % (len(lists.ranges) - 1)

    ref = lambda t: '\t.long .Lt_%s-.Lcu\n' % t
    entry = lambda code, *parts: '\t.byte %d\n' % code + ''.join(parts)
    end = '\t.byte 0\n'
    param = lambda t, line, a, b, r, n: entry(7, ref(t), u3(str(line)), lists.loc((n[1] if isinstance(n, tuple) else a, b, reg(r))), string(n[0] if isinstance(n, tuple) else n))
    memory = lambda t, line, offset, n: entry(9, ref(t), u3(str(line)), '\t.byte 4,%s\n' % slot(offset), string(n))
    fn = lambda n, line, *parts: entry(5, ref('int'), u3(str(line)), where(function_form, n, '.L%s_end' % n), '\t.byte 1,0x9c\n', string(n), *parts, end)
    info = section('.debug_info') + '''.Lcu:\t.long .Le-.Ls
.Ls:\t.short 5
\t.byte 1,8
\t.long .Lab
\t.byte 1
\t.long .Lline,.Laddr_base,.Lrng_base,.Lloc_base
\t.quad .Ltext0
\t.long .Lmain_end-.Ltext0
\t.short 0x1d
''' + string('buster wavefront') + string('r.c') + string('/proj')
    info += '.Lt_int:' + entry(2, '\t.byte 5,4\n', string('int')) + '.Lt_char:' + entry(2, '\t.byte 6,1\n', string('char'))
    info += '.Lt_pint:' + entry(3, ref('int')) + '.Lt_pchar:' + entry(3, ref('char')) + '.Lt_ppchar:' + entry(3, ref('pchar'))
    info += '.Lt_int4:' + entry(4, ref('int'), entry(6, '\t.byte 4\n'), end)
    info += '.Lt_sq:' + entry(10, ref('int'), u3('3'), string('sq'), '.Lt_sqv:', entry(11, ref('int'), u3('3'), string('v')), end)
    info += '.Lt_peek:' + entry(10, ref('int'), u3('3'), string('peek'), '.Lt_peekp:', entry(11, ref('pint'), u3('3'), string('p')), end)
    info += fn('step', 5, param('int', 5, '.Ls1', '.Ls2', 3, 'v'), entry(12, ref('sq'), where(inline_form, '.Li0', '.Li1'), u3('7'), '\t.byte 12\n', entry(13, ref('sqv'), '\t.byte 4,%s\n' % slot(-32)), end))
    info += fn('work', 9, param('int', 9, '.Lw1', '.Lw7', 3, 'n'))
    info += fn('check', 16, param('pint', 16, '.Lc1', '.Lc5', 3, 'p'), memory('int4', 18, -48, 'big'), entry(12, ref('peek'), where(inline_form, '.Lc4', '.Lc6'), u3('22'), '\t.byte 12\n', entry(13, ref('peekp'), '\t.byte 1,0x53\n'), end))
    info += fn('main', 24, param('int', 24, '.Lm1', '.Lm5', 3, 'argc'), memory('int', 27, -32, 'r'))
    info += entry(14, ref('pint'), u3('4'), '\t.byte 2,0xa1,0\n', string('cell')) + end + '.Le:\n'
    abbreviations = section('.debug_abbrev') + '''.Lab:\t.byte 1,0x11,1,0x10,0x17,0x73,0x17,0x74,0x17
\t.uleb128 0x8c
\t.byte 0x17,0x11,1,0x12,6,0x13,5,0x25,8,3,8,0x1b,8,0,0
\t.byte 2,0x24,0,0x3e,0xb,0xb,0xb,3,8,0,0
\t.byte 3,0xf,0,0x49,0x13,0,0
\t.byte 4,1,1,0x49,0x13,0,0
\t.byte 5,0x2e,1,0x49,0x13,0x3a,0x21,1,0x3b,0xf,%s,0x40,0x18,0x27,0x19,0x3f,0x19,3,8,0,0
\t.byte 6,0x21,0,0x37,0xb,0,0
\t.byte 7,5,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,2,0x22,3,8,0,0
\t.byte 9,0x34,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,2,0x18,3,8,0,0
\t.byte 10,0x2e,1,0x49,0x13,0x3a,0x21,1,0x3b,0xf,0x20,0x21,3,0x27,0x19,3,8,0,0
\t.byte 11,5,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,3,8,0,0
\t.byte 12,0x1d,1,0x31,0x13,%s,0x58,0x21,1,0x59,0xf,0x57,0xb,0,0
\t.byte 13,5,0,0x31,0x13,2,0x18,0,0
\t.byte 14,0x34,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,2,0x18,0x3f,0x19,3,8,0,0
\t.byte 0
''' % (FORMS[function_form], FORMS[inline_form])
    rows = [('step', 6, 0, 0), ('.Ls1', 7, 15, 10), ('.Li0', 3, 38, 0), ('.Li1', 7, 18, 0), ('.Ls2', 8, 1, 11), ('work', 10, 0, 0), ('.Lw1', 11, 9, 10), ('.Lw2', 12, 14, 0), ('.Lw3', 12, 23, 0),
            ('.Lw4', 13, 14, 0), ('.Lw5', 12, 30, 0), ('.Lw6', 14, 12, 0), ('.Lw7', 15, 1, 11), ('check', 17, 0, 0), ('.Lc1', 19, 9, 10), ('.Lc2', 20, 11, 0), ('.Lc3', 21, 5, 0), ('.Lc4', 3, 87, 0), ('.Lc6', 22, 5, 0),
            ('.Lc5', 23, 1, 11), ('main', 25, 0, 0), ('.Lm1', 26, 12, 10), ('.Lm2', 27, 13, 0), ('.Lm3', 28, 17, 0), ('.Lm4', 28, 12, 0), ('.Lm5', 29, 1, 11)]
    if not lists.ranges:
        lists.rng('.Ltext0', '.Lmain_end')  # the unit names the table, so it has to exist
    table = aranges('.Lmain_end') if with_aranges else ''
    exe = path('r-%s-%s%s%s' % (function_form.replace(' ', '-'), inline_form.replace(' ', '-'), '' if restores else '-no-restore', '-aranges' if with_aranges else ''))
    obj = assemble(code(restores) + abbreviations + info + addresses(slots) + lists.sections() + line_program('r.c', rows, '.Lmain_end', directory=os.path.dirname(exe)) + table + NO_STACK, os.path.basename(exe) + '.o')
    must(['clang', '-no-pie', obj, '-o', exe])
    return exe


clean = lambda t: ''.join(c for c in t if c == '\n' or ' ' <= c <= '~')
with open(path('r.c'), 'w') as f:
    f.write(SOURCE)
version = lambda cmd: run(cmd).splitlines()[0]
print(version(['addr2line', '--version']), '|', version(['eu-addr2line', '--version']), '|', version(['valgrind', '--version']), '|', version([PERF, '--version']), '|', run([SYMBOLIZER, '--version']).splitlines()[1].strip())
inlined_at = lambda exe: next(l.split(':')[0].strip() for l in run(['objdump', '-d', '--no-show-raw-insn', exe]).splitlines() if 'imul' in l and '(%rbp)' in l)
chain = lambda cmd, at: ' < '.join('%s %s' % (a, b.split('/')[-1]) for a, b in zip(*[iter(run([*cmd, '0x' + at]).split())] * 2)).replace(' < ??', '')
with open(path('c.c'), 'w') as f:
    f.write('static inline __attribute__((always_inline)) int sq(int v) { return v * v; }\nint step(int v)\n{\n    return sq(v) + 1;\n}\nint main(int argc, char **argv) { return step(argc); }\n')
for flags in (['-g'], ['-g', '-gdwarf-aranges']):
    must(['clang', '-O0', *flags, path('c.c'), '-o', path('c')])
    print("clang's own %s: elfutils reads the inlined call as %s" % (' '.join(flags), chain(['eu-addr2line', '-f', '-i', '-e', path('c')], inlined_at(path('c')))))
for functions, inlined, with_aranges in (('offset pair', 'offset pair', False), ('offset pair', 'own address', False), ('offset pair', 'own slot', False), ('offset pair', 'list offset', False), ('own address', 'own address', False),
                                    ('offset pair', 'own slot', True), ('offset pair from its own base', 'own slot', True), ('offset pair in four bytes', 'own slot', True)):
    exe = build(functions, inlined, with_aranges=with_aranges)
    print('\n== functions by %s, inlined calls by %s%s: --verify: %s' % (functions, inlined, ', with .debug_aranges' if with_aranges else '', run([DWARFDUMP, '--verify', exe]).splitlines()[-1]))
    print('the inlined call: addr2line %s | elfutils %s | LLVM %s' % tuple(chain([*tool, '-f', '-i', '-e', exe], inlined_at(exe)) for tool in (['addr2line'], ['eu-addr2line'], [SYMBOLIZER, '--output-style=GNU'])))
    gdb = run(['gdb', '-nx', '-batch', '-ex', 'set debuginfod enabled off', '-ex', 'break work', '-ex', 'run', '-ex', 'info scope work', '-ex', 'bt', exe])
    lldb = run(['lldb', '-b', '-o', 'b work', '-o', 'run', '-o', 'frame variable', '-o', 'bt', '-o', 'kill', exe])
    print('in work: gdb %s | lldb %s' % (' < '.join(re.findall(r'^#\d+ +(?:0x\w+ in )?(\w+ \([^)]*\) at \S+)', gdb, re.M)).replace(os.path.dirname(exe) + '/', ''),
                                          ' < '.join(re.findall(r'frame #\d+: \S+ \S+`((?:work|main)\([^)]*\) at \S+)', lldb)[1:]) + ', ' + ', '.join(re.findall(r'^\((int\) n = \d+)', lldb, re.M)).replace(')', '')))
    print('objdump --inlines: %s' % ('names sq' if re.search(r'inlined by', run(['objdump', '-d', '-l', '--inlines', '--disassemble=step', exe])) else 'no inlined call'))
    out = clean(run(['valgrind', '--vgdb=no', '--read-var-info=yes', '--read-inline-info=yes', exe]))
    errors = re.findall(r'(Conditional jump[^\n]*|Invalid read[^\n]*|Syscall param[^\n]*|(?:at|by) 0x\w+: (?:check|main|step|sq|peek)[^\n]*| Location 0x[^\n]*|declared at[^\n]*|Address 0x[^\n]*)', out)
    print('valgrind:', ' / '.join(re.sub(r'0x[0-9A-Fa-f]+', '0x..', e.strip()) for e in errors))

print('\nperf record --call-graph dwarf on the hot loop: work calls step, which inlines sq')
for functions, inlined, restores in (('offset pair', 'offset pair', True), ('offset pair', 'own address', True), ('offset pair', 'offset pair', False)):
    exe = build(functions, inlined, restores)
    data = path('perf.data')
    run([PERF, 'record', '-q', '-e', 'cpu-clock', '-F', '20000', '--call-graph', 'dwarf,1024', '-o', data, exe, 'x'])
    samples = [s for s in run([PERF, 'script', '-i', data, '--inline', '-F', 'ip,sym,srcline', '--no-demangle']).split('\n\n') if 'step' in s or 'work' in s]
    ret = '%x' % int(next(l.split()[0] for l in run(['nm', exe]).splitlines() if l.endswith(' step_ret')), 16)
    names = lambda s: [m.group(1) for m in re.finditer(r'^\s*[0-9a-f]+ ([\w.\[\]]+(?: \(inlined\))?)', s, re.M)]
    whole = lambda ss: sum('main' in names(s) and 'work' in names(s) for s in ss)
    at_ret = [s for s in samples if re.match(r'\s*0*%s ' % ret, s)]
    in_sq = [s for s in samples if 'sq' in ' '.join(names(s))]
    print('  functions by %s, inlined calls by %s, %s: %d samples, %d reach main; %d at the ret, %d of them reach main; %d name sq' % (
        functions, inlined, 'registers restored at ret' if restores else 'NOT restored at ret', len(samples), whole(samples), len(at_ret), whole(at_ret), len(in_sq)))
    if at_ret:
        chains = collections.Counter(' < '.join(names(s)[:3]) for s in at_ret)
        print('    chains at the ret:', ', '.join('%s (%d)' % c for c in chains.most_common(3)))
    if in_sq:
        print('    one sample in sq:', ' < '.join(names(in_sq[0])[:5]), '| lines', re.findall(r'(r\.c:\d+)', in_sq[0])[:4])
