# The design's variable locations and unwind rows, read by gdb and lldb at every instruction of hand-made functions that
# have wavefront's prologue, epilogue, realign stub and borrowed registers. WANT says where each variable must be
# readable and with which value; anywhere else it must be hidden, and the caller's registers must always be right.
# Then the same program with one planted fault at a time, each of which must be caught.
#   python3 -I every_instruction.py
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import DWARFDUMP, assemble, must, path, put, run
from dwarf import NO_STACK, Lists, addresses, line_program, reg, s3, slot, string, u3

PROLOGUE = '''\tpush rbp
\t.cfi_def_cfa_offset 16
\t.cfi_offset rbp,-16
\tmov rbp,rsp
\t.cfi_def_cfa_register rbp
'''
SAVED = [('rbx', 8), ('r13', 16), ('r14', 24), ('r15', 32)]
SECOND_FRAME = '\t.cfi_escape 0x0f,5,0x76,0,6,0x23,0x10\n'  # DW_CFA_def_cfa_expression: DW_OP_breg6 0, deref, plus 16


def push(n):
    return ''.join('\tpush %s\n' % r for r, _ in SAVED[:n]) + ''.join('\t.cfi_offset %s,-%d\n' % (r, at + 16) for r, at in SAVED[:n])


def code(fault):
    restore = lambda n: '' if fault == 'no restore at ret' else ''.join('\t.cfi_restore %s\n' % r for r in ['rbp'] + [r for r, _ in SAVED[:n]])
    leave = lambda n: '\tleave\n' + ('' if fault == 'stale row after leave' else '\t.cfi_def_cfa rsp,8\n') + restore(n) + '.L%s_ret:\tret\n'
    rule = fault != 'no temporary rule'
    stale = fault == 'stale row after the first restore of rbp'
    f = {}
    # int bsaved(int keep): cpuid while keep lives in rbx, which the prologue saved
    f['bsaved'] = PROLOGUE + push(1) + '''\tsub rsp,264
\tmovsxd rbx,edi
.Lbs_home:\tmov dword ptr [rbp-16],0
\tpush rbx
.Lbs_p:\tmov eax,dword ptr [rbp-16]
\txor ecx,ecx
\tcpuid
\tmov dword ptr [rbp-32],eax
\tmov dword ptr [rbp-24],ebx
\tmov dword ptr [rbp-40],ecx
\tmov dword ptr [rbp-48],edx
\tpop rbx
.Lbs_q:\tmov eax,ebx
\tjmp .Lbs_ep
.Lbs_ep:\tmov rbx,qword ptr [rbp-8]
.Lbs_r:''' + leave(1) % 'bsaved'
    # void bfree(void): the same with no home at all, so the prologue saved nothing and the caller's rbx is only at [rsp]
    f['bfree'] = PROLOGUE + '''\tsub rsp,272
\tmov dword ptr [rbp-16],0
\tpush rbx
''' + ('\t.cfi_escape 0x10,3,2,0x77,0\n' if rule else '') + '''\tmov eax,dword ptr [rbp-16]
\txor ecx,ecx
\tcpuid
\tmov dword ptr [rip+gout],eax
\tmov dword ptr [rip+gout+4],ebx
\tmov dword ptr [rip+gout+8],ecx
\tmov dword ptr [rip+gout+12],edx
\tpop rbx
''' + ('\t.cfi_restore rbx\n' if rule else '') + '\tmov eax,1\n\tjmp .Lbf_ep\n.Lbf_ep:' + leave(0) % 'bfree'
    # int cmpx(int keep, T *object, T *expected): a 16-byte compare-exchange, called once for each outcome
    f['cmpx'] = PROLOGUE + push(1) + '''\tsub rsp,264
\tmovsxd rbx,edi
.Lcx_home:\tmov r11,rsi
\tmov r10,rdx
\tpush rbx
.Lcx_p:\tmov rax,qword ptr [r10]
\tmov rdx,qword ptr [r10+8]
\tmov ebx,5
\tmov ecx,6
\tlock cmpxchg16b [r11]
\tje .Lcx_ok
\tmov qword ptr [r10],rax
\tmov qword ptr [r10+8],rdx
\txor eax,eax
\tjmp .Lcx_done
.Lcx_ok:\tmov eax,1
.Lcx_done:\tpop rbx
.Lcx_q:\tadd eax,ebx
\tjmp .Lcx_ep
.Lcx_ep:\tmov rbx,qword ptr [rbp-8]
.Lcx_r:''' + leave(1) % 'cmpx'
    # void two(struct { long a; double b; } s): it arrives in rdi and xmm0
    f['two'] = PROLOGUE + '''\tsub rsp,272
\tmov qword ptr [rbp-32],rdi
.Lt1:\tmovsd qword ptr [rbp-24],xmm0
.Lt2:\txor edi,edi
\txorps xmm0,xmm0
\tmov rax,qword ptr [rbp-32]
\tjmp .Lt_ep
.Lt_ep:''' + leave(0) % 'two'
    # int reuse(int x, int *p): { int s = 0; { int a = 2 * x; s += a; } { int b = *p; s += b; } }, a and b in one register
    f['reuse'] = PROLOGUE + push(4) + '''\tsub rsp,256
\tmovsxd rbx,edi
.Lru_x:\tmov r13,rsi
.Lru_p:\tmov r14d,0
.Lru_s:\tmov eax,ebx
\tadd eax,eax
\tmov r15d,eax
.Lru_a:\tadd r14d,r15d
.Lru_a2:\tmov eax,dword ptr [r13]
\tmov r15d,eax
.Lru_b:\tadd r14d,r15d
.Lru_b2:\tmov eax,r14d
\tjmp .Lru_ep
.Lru_ep:\tmov rbx,qword ptr [rbp-8]
.Lru_r1:\tmov r13,qword ptr [rbp-16]
.Lru_r2:\tmov r14,qword ptr [rbp-24]
.Lru_r3:\tmov r15,qword ptr [rbp-32]
''' + leave(4) % 'reuse'
    # int re7(int a1, ..., int a7) with a local aligned to 64: a second frame, and a copy of a7 beside it that changes
    f['re7'] = PROLOGUE + push(1) + '''\t.byte 0xe9
\t.long .Lre_stub-.-4
\t.byte 0x66,0x90
''' + SECOND_FRAME + '''.Lre_b:\tmovsxd rbx,edi
.Lre_h:\tmov dword ptr [rbp-64],77
.Lre_big:\tmov dword ptr [rbp+16],700
.Lre_mod:\tmov eax,dword ptr [rbp+16]
\tadd eax,dword ptr [rbp-64]
\tjmp .Lre_ep
.Lre_ep:\tmov rbp,qword ptr [rbp]
''' + ('' if stale else '\t.cfi_def_cfa rbp,16\n') + '''\t.cfi_remember_state
.Lre_sw:\tmov rbx,qword ptr [rbp-8]
.Lre_r:''' + leave(1) % 're7' + ('' if fault == 'no rules for the stub' else '\t.cfi_restore_state\n' + ('\t.cfi_def_cfa rbp,16\n' if stale else '')) + '''.Lre_stub:\tlea r11,[rbp-32]
\tand r11,-64
\tlea rsp,[r11-256]
\tmov qword ptr [r11],rbp
\tmov r10,qword ptr [rbp+8]
\tmov qword ptr [r11+8],r10
\tmov r10,qword ptr [rbp+16]
\tmov qword ptr [r11+16],r10
\tmov rbp,r11
''' + SECOND_FRAME + '\tjmp .Lre_b\n'
    f['main'] = PROLOGUE + push(4) + '''\tsub rsp,320
\tmov ebx,1001
\tmov r13d,1002
\tmov r14d,1003
\tmov r15d,1004
\tmov dword ptr [rbp-40],7
.Lm1:\tmov edi,21
\tcall bsaved
\tcall bfree
\tmov qword ptr [rbp-64],1
\tmov qword ptr [rbp-56],2
\tmov qword ptr [rbp-80],1
\tmov qword ptr [rbp-72],2
\tmov edi,22
\tlea rsi,[rbp-64]
\tlea rdx,[rbp-80]
\tcall cmpx
\tmov edi,23
\tlea rsi,[rbp-64]
\tlea rdx,[rbp-80]
\tcall cmpx
\tmovabs rax,0x4004000000000000
\tmovq xmm0,rax
\tmov edi,1234
\tcall two
\tmov edi,21
\tlea rsi,[rbp-40]
\tcall reuse
\tmov edi,1
\tmov esi,2
\tmov edx,3
\tmov ecx,4
\tmov r8d,5
\tmov r9d,6
\tsub rsp,8
\tpush 7
\tcall re7
\tadd rsp,16
\txor eax,eax
\tjmp .Lm_ep
.Lm_ep:\tmov rbx,qword ptr [rbp-8]
\tmov r13,qword ptr [rbp-16]
\tmov r14,qword ptr [rbp-24]
\tmov r15,qword ptr [rbp-32]
''' + leave(4) % 'main'
    text = '\t.intel_syntax noprefix\n\t.text\n.Ltext0:\n'
    for name, body in f.items():
        text += '%s\t.type %s,@function\n%s:\t.cfi_startproc\n%s\t.cfi_endproc\n.L%s_end:\t.size %s,.-%s\n' % ('\t.globl main\n' if name == 'main' else '', name, name, body, name, name, name)
    return text + '\t.att_syntax\n\t.local gout\n\t.comm gout,16,16\n'


ABBREVIATIONS = '''\t.section .debug_abbrev,"",@progbits
.Lab:\t.byte 1,0x11,1,0x10,0x17,0x73,0x17,0x74,0x17
\t.uleb128 0x8c
\t.byte 0x17,0x11,1,0x12,6,0x13,5,0x25,8,3,8,0x1b,8,0,0
\t.byte 2,0x24,0,0x3e,0xb,0xb,0xb,3,8,0,0
\t.byte 3,0xf,0,0x49,0x13,0,0
\t.byte 4,0x13,1,0xb,0xb,3,8,0,0
\t.byte 5,0x2e,1,0x49,0x13,0x55,0x23,0x3a,0x21,1,0x3b,0xf,0x40,0x18,0x27,0x19,3,8,0,0
\t.byte 7,5,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,2,0x22,3,8,0,0
\t.byte 8,0x34,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,2,0x22,3,8,0,0
\t.byte 9,0x34,0,0x49,0x13,0x3a,0x21,1,0x3b,0xf,2,0x18,3,8,0,0
\t.byte 10,0xb,1,0x55,0x23,0,0
\t.byte 11,0xd,0,0x49,0x13,0x38,0xb,3,8,0,0
\t.byte 0
'''


def build(fault=''):
    """The program, linked; its debug information follows the design's table except for the fault."""
    lists = Lists()
    loc, rng = lists.loc, lists.rng
    second = lambda offset: '0x76,' + s3(offset)  # DW_OP_breg6, from the realigned rbp
    ref = lambda t: '\t.long .Lt_%s-.Lcu\n' % t
    param = lambda t, l, where, n: '\t.byte 7\n' + ref(t) + u3(str(l)) + where + string(n)
    local = lambda t, l, where, n: '\t.byte 8\n' + ref(t) + u3(str(l)) + where + string(n)
    scope = lambda a, b, body: '\t.byte 10\n' + rng(a, b) + body + '\t.byte 0\n'
    fn = lambda n, l, body: '\t.byte 5\n' + ref('int') + rng(n, '.L%s_end' % n) + u3(str(l)) + '\t.byte 1,0x9c\n' + string(n) + body + '\t.byte 0\n'

    def keep(start, p):
        home, borrowed, back, gone = ['.L%s_%s' % (p, x) for x in ('home', 'p', 'q', 'r')]
        entries = [(start, home, reg(5)), (home, borrowed, reg(3)), (borrowed, back, '0x77,0'), (back, gone, reg(3))]
        if fault == 'no split for the borrow':
            entries = [(start, home, reg(5)), (home, gone, reg(3))]
        elif fault == 'body range deleted':
            entries = [entries[0], entries[2]]
        elif fault == 'range one instruction late':
            entries[3] = (back + '+2', gone, reg(3))
        elif fault == 'register kept past the epilogue':
            entries[3] = (back, '.L%s_end' % start, reg(3))
        return loc(*entries)

    cut = '.Lt1' if fault == 'switch after the first store' else '.Lt2'
    pieces = reg(5) + ',0x93,8,0x61,0x93,8'
    a7 = [('re7', '.Lre_b', slot(0)), ('.Lre_b', '.Lre_sw', second(16)), ('.Lre_stub', '.Lre7_end', slot(0))]
    if fault == 'original slot in the body':
        a7 = [('re7', '.Lre7_end', slot(0))]
    elif fault == 'nothing in the stub':
        a7 = a7[:2]
    b_from = '.Lru_a2' if fault == 'new owner before its value' else '.Lru_b'
    info = '''\t.section .debug_info,"",@progbits
.Lcu:\t.long .Le-.Lsx
.Lsx:\t.short 5
\t.byte 1,8
\t.long .Lab
\t.byte 1
\t.long .Lline,.Laddr_base,.Lrng_base,.Lloc_base
\t.quad .Ltext0
\t.long .Lmain_end-.Ltext0
\t.short 0x1d
''' + string('buster wavefront') + string('w.c') + string('/proj')
    for n, enc, size in (('int', 5, 4), ('long', 5, 8), ('double', 4, 8)):
        info += '.Lt_%s:\t.byte 2,%d,%d\n' % (n, enc, size) + string(n)
    info += '.Lt_pint:\t.byte 3\n' + ref('int')
    info += '.Lt_S:\t.byte 4,16\n' + string('S') + '\t.byte 11\n' + ref('long') + '\t.byte 0\n' + string('a') + '\t.byte 11\n' + ref('double') + '\t.byte 8\n' + string('b') + '\t.byte 0\n'
    info += fn('bsaved', 1, param('int', 1, keep('bsaved', 'bs'), 'keep')) + fn('bfree', 2, '') + fn('cmpx', 3, param('int', 3, keep('cmpx', 'cx'), 'keep'))
    info += fn('two', 4, param('S', 4, loc(('two', cut, pieces), (cut, '.Ltwo_end', slot(-48))), 's'))
    info += fn('reuse', 5, param('int', 5, loc(('reuse', '.Lru_x', reg(5)), ('.Lru_x', '.Lru_r1', reg(3))), 'x')
               + param('pint', 5, loc(('reuse', '.Lru_p', reg(4)), ('.Lru_p', '.Lru_r2', reg(13))), 'p')
               + local('int', 6, loc(('.Lru_s', '.Lru_r3', reg(14))), 's')
               + scope('.Lru_s', '.Lru_a2', local('int', 7, loc(('.Lru_a', '.Lru_a2', reg(15))), 'a'))
               + scope('.Lru_a2', '.Lru_b2', local('int', 8, loc((b_from, '.Lru_b2', reg(15))), 'b')))
    info += fn('re7', 9, param('int', 9, loc(('re7', '.Lre_h', reg(5)), ('.Lre_h', '.Lre_r', reg(3)), ('.Lre_stub', '.Lre7_end', reg(5))), 'a1')
               + param('int', 9, loc(*a7), 'a7') + local('int', 10, loc(('.Lre_b', '.Lre_sw', second(-64))), 'big'))
    callers = ''.join(local('int', 20 + k, loc(('.Lm1', '.Lm_ep', reg(r))), n) for k, (n, r) in enumerate((('m1', 3), ('m2', 13), ('m3', 14), ('m4', 15))))
    info += fn('main', 12, callers + '\t.byte 9\n' + ref('int') + u3('25') + '\t.byte 4,' + slot(-56) + '\n' + string('v')) + '\t.byte 0\n.Le:\n'

    rows = [(name, line, 0, 0) for name, line in (('bsaved', 1), ('bfree', 2), ('cmpx', 3), ('two', 4), ('reuse', 5), ('re7', 9), ('main', 12))]
    rest = addresses(['.Ltext0']) + lists.sections() + line_program('w.c', rows, '.Lmain_end') + NO_STACK
    rest += '\t.section .marks,"a",@progbits\n\t.globl marks\nmarks:' + ''.join('\t.quad %s\n' % m for m in MARKS)
    exe = path('every')
    must(['clang', '-no-pie', assemble(code(fault) + ABBREVIATIONS + info + rest, 'every.o'), '-o', exe])
    return exe


MARKS = re.findall(r'^(\.L\w+):', code('').replace('\\n', '\n'), re.M)
MARKS = [m for m in MARKS if m != '.Ltext0'] + ['bsaved', 'bfree', 'cmpx', 'two', 'reuse', 're7']
# What must be readable: (from, to, value). A value of None is the argument of the call at hand, 'any' is not checked.
CONTRACT = '''
marks = %r
WANT = {
    'bsaved': {'keep': [('bsaved', '.Lbs_r', 21)]},
    'bfree': {},
    'cmpx': {'keep': [('cmpx', '.Lcx_r', None)]},
    'two': {'s': [('two', '.Ltwo_end', (1234, 2.5))]},
    'reuse': {'x': [('reuse', '.Lru_r1', 21)], 'p': [('reuse', '.Lru_r2', 'any')],
              's': [('.Lru_s', '.Lru_a2', 0), ('.Lru_a2', '.Lru_b2', 42), ('.Lru_b2', '.Lru_r3', 49)],
              'a': [('.Lru_a', '.Lru_a2', 42)], 'b': [('.Lru_b', '.Lru_b2', 7)]},
    're7': {'a1': [('re7', '.Lre_r', 1), ('.Lre_stub', '.Lre7_end', 1)],
            'a7': [('re7', '.Lre_mod', 7), ('.Lre_mod', '.Lre_sw', 700), ('.Lre_stub', '.Lre7_end', 7)],
            'big': [('.Lre_b', '.Lre_big', 'any'), ('.Lre_big', '.Lre_sw', 77)]},
}
ORDER = ['bsaved', 'bfree', 'cmpx', 'cmpx', 'two', 'reuse', 're7']


def judge(fn, call, pc, M, get, older):
    bad = []
    for name, ranges in WANT[fn].items():
        want = 'hidden'
        for a, b, v in ranges:
            if M[a] <= pc < M[b]:
                want = v if v is not None else 20 + call
        got = get(name)
        if not (got is None if want == 'hidden' else got is not None if want == 'any' else got == want):
            bad.append('%%s+%%d: %%s should be %%s, reads %%s' %% (fn, pc - M[fn], name, want, got))
    o = older()
    if o != ('main', [1001, 1002, 1003, 1004], 7):
        bad.append("%%s+%%d: the caller reads %%s" %% (fn, pc - M[fn], o))
    return bad


def report(tool, n, bad):
    print('RESULT %%s: %%d instructions, %%d wrong%%s' %% (tool, n, len(bad), ''.join('; ' + b for b in bad[:2])))
''' % MARKS
GDB = '''
import gdb
for c in ('set debuginfod enabled off', 'set confirm off', 'set pagination off', 'set style enabled off'):
    gdb.execute(c)
for f in WANT:
    gdb.execute('break *&' + f, to_string=True)
gdb.execute('run', to_string=True)
base = int(gdb.parse_and_eval('(unsigned long)&marks'))
M = {m: int(gdb.parse_and_eval('*(unsigned long*)%d' % (base + 8 * k))) for k, m in enumerate(marks)}


def val(frame, name):
    try:
        v = frame.read_var(name)
        return None if v.is_optimized_out else (int(v['a']), float(v['b'])) if name == 's' and v.type.code == gdb.TYPE_CODE_STRUCT else int(v)
    except (gdb.error, ValueError):
        return None


n, bad = 0, []
for call, fn in enumerate(ORDER):
    while gdb.newest_frame().name() == fn:
        f = gdb.newest_frame()
        o = f.older()
        bad += judge(fn, call, f.pc(), M, lambda name: val(f, name), lambda: (o.name(), [val(o, 'm%d' % k) for k in (1, 2, 3, 4)], val(o, 'v')) if o else None)
        n += 1
        gdb.execute('stepi', to_string=True)
    if call + 1 < len(ORDER):
        gdb.execute('continue', to_string=True)
report('gdb', n, bad)
'''
LLDB = '''
import lldb
target = lldb.debugger.GetSelectedTarget()
lldb.debugger.SetAsync(False)
for f in WANT:
    target.BreakpointCreateBySBAddress(target.FindSymbols(f)[0].GetSymbol().GetStartAddress())
process = target.LaunchSimple(None, None, '/')
thread = process.GetSelectedThread()
error = lldb.SBError()
base = target.FindSymbols('marks')[0].GetSymbol().GetStartAddress().GetLoadAddress(target)
M = {m: process.ReadUnsignedFromMemory(base + 8 * k, 8, error) for k, m in enumerate(marks)}


def one(v, real=False):
    if not v.IsValid() or v.GetError().Fail() or v.GetValue() is None:
        return None
    return float(v.GetValue()) if real else v.GetValueAsSigned()


def val(frame, name):
    v = frame.FindVariable(name)
    if not v.IsValid() or v.GetError().Fail() or v.GetNumChildren() != 2:
        return one(v)
    a, b = one(v.GetChildMemberWithName('a')), one(v.GetChildMemberWithName('b'), True)
    return None if a is None or b is None else (a, b)


n, bad = 0, []
for call, fn in enumerate(ORDER):
    while thread.GetFrameAtIndex(0).GetFunctionName() == fn and n < 1000:
        f, o = thread.GetFrameAtIndex(0), thread.GetFrameAtIndex(1)
        bad += judge(fn, call, f.GetPC(), M, lambda name: val(f, name), lambda: (o.GetFunctionName(), [val(o, 'm%d' % k) for k in (1, 2, 3, 4)], val(o, 'v')))
        n += 1
        thread.StepInstruction(False)
    if call + 1 < len(ORDER):
        process.Continue()
report('lldb', n, bad)
process.Kill()
'''


def at_ret(exe):
    """The unwind rows at every ret, from readelf: no register may be looked up below the stack pointer there."""
    symbols = {l.split()[2]: int(l.split()[0], 16) for l in run(['nm', exe]).splitlines() if len(l.split()) == 3}
    code_ = run(['objdump', '-d', '--no-show-raw-insn', exe])
    bad, rows = [], 0
    for part in run(['readelf', '--debug-dump=frames-interp', exe]).split('\n\n'):
        m = re.search(r'pc=([0-9a-f]+)\.\.([0-9a-f]+)', part)
        name = next((n for n, a in symbols.items() if m and a == int(m.group(1), 16) and n in WANT_NAMES), None)
        if not name:
            continue
        columns = part.split('\n')[1].split()
        for l in part.split('\n')[2:]:
            cells = l.split()
            if cells and re.search(r'^\s*%x:\s+ret' % int(cells[0], 16), code_, re.M):
                rows += 1
                low = [c for c, v in zip(columns[2:], cells[2:]) if c != 'ra' and v != 'u']
                bad += ['%s: %s is looked up below rsp' % (name, ', '.join(low))] if low else []
    return 'RESULT rows at ret: %d, %d wrong%s' % (rows, len(bad), ''.join('; ' + b for b in bad[:2]))


WANT_NAMES = {'bsaved', 'bfree', 'cmpx', 'two', 'reuse', 're7', 'main'}


def results(exe, tools):
    out = []
    for tool in tools:
        if tool == 'ret':
            out.append(at_ret(exe))
            continue
        script = put(tool + '.py', CONTRACT + (GDB if tool == 'gdb' else LLDB))
        text = run(['gdb', '-nx', '-batch', '-ex', 'python exec(open("%s").read())' % script, exe] if tool == 'gdb' else
                   ['lldb', '-b', '-o', 'script exec(open("%s").read(), globals())' % script, exe])
        out.append(next((l for l in text.splitlines() if l.startswith('RESULT')), 'RESULT %s: no result\n%s' % (tool, text[-800:])))
    return [o[7:] for o in out]


if __name__ == '__main__':
    print(run(['gdb', '--version']).splitlines()[0], '|', run(['lldb', '--version']).splitlines()[0])
    exe = build()
    print('the design (llvm-dwarfdump --verify: %s)' % run([DWARFDUMP, '--verify', exe]).splitlines()[-1])
    for r in results(exe, ('gdb', 'lldb', 'ret')):
        print('  ' + r)
    caught = 0
    faults = ('no split for the borrow', 'body range deleted', 'range one instruction late', 'register kept past the epilogue', 'new owner before its value',
              'switch after the first store', 'original slot in the body', 'nothing in the stub', 'no temporary rule', 'no rules for the stub',
              'stale row after the first restore of rbp', 'stale row after leave', 'no restore at ret')
    print('planted faults, each of which must be caught')
    for fault in faults:
        r = results(build(fault), ('ret',) if fault == 'no restore at ret' else ('gdb',))[0]
        ok = re.search(r', 0 wrong', r) is None and 'no result' not in r
        caught += ok
        print('  %-40s %s  %s' % (fault, 'caught' if ok else 'MISSED', r[:230]))
    print('caught %d of %d' % (caught, len(faults)))
