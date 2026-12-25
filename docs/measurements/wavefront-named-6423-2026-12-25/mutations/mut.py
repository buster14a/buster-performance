# mut.py: plants one mistake at a time in the marking of tests (buster#6423) and says which check notices it
import os, subprocess, sys, shutil
S = '/tmp/claude-0/s/784911910304/scratchpad'
T = S + '/t/dead/mtree'
E = 'src/buster/compiler/c_wavefront_encode.c'
L = 'src/buster/compiler/c_wavefront_lower.c'
M = [
    ('homes', E, '(used & homes) == 0u && ', '(used | homes) != 0u && '),
    ('home-first', E, '            uint32_t used = 1u << reg;\n', '            uint32_t used = 0u;\n'),
    ('home-second', E, '                used |= 1u << reg;\n', ''),
    ('any-condition', E, ' && (cc == WF_CC_E || cc == WF_CC_NE);', ' && cc < 16u;'),
    ('any-user', E, '(op == WF_MOP_SETCC || op == WF_MOP_JCC_REL32) && ', 'op < 64u && '),
    ('no-equal', E, '(cc == WF_CC_E || cc == WF_CC_NE);', 'cc == WF_CC_NE;'),
    ('no-setcc', E, '(op == WF_MOP_SETCC || op == WF_MOP_JCC_REL32)', '(op == WF_MOP_JCC_REL32)'),
    ('no-jcc', E, '(op == WF_MOP_SETCC || op == WF_MOP_JCC_REL32)', '(op == WF_MOP_SETCC)'),
    ('no-move', E, 'if (next < total && (mops[next] & to_any)', 'if (false && (mops[next] & to_any)'),
    ('no-compare', E, ' || mops[next] == wf_mop_pack(WF_MOP_CMP_RI, 3u, reg, 0u, 0u, 0u, 0);', ';'),
    ('any-constant', E, 'mops[next] == wf_mop_pack(WF_MOP_CMP_RI, 3u, reg, 0u, 0u, 0u, 0);', '(uint32_t)mops[next] == (uint32_t)wf_mop_pack(WF_MOP_CMP_RI, 3u, reg, 0u, 0u, 0u, 0);'),
    ('half-the-lanes', E, '    for (uint32_t i = 0u; i < total; i += 8u)\n    {\n        const __mmask8 lanes = (__mmask8)_bzhi_u32(0xffu, total - i);\n        uint32_t left', '    for (uint32_t i = 0u; i < total; i += 8u)\n    {\n        const __mmask8 lanes = (__mmask8)_bzhi_u32(0xfu, total - i);\n        uint32_t left'),
    ('gnu-test', L, "wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_OR_RR, csz, rreg, rreg, 0u, 0u, 0));", "wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_TEST_RR, csz, rreg, rreg, 0u, 0u, 0));"),
    ('weak-is-there', E, 'eng->syms[r.sym_idx].shndx == SHN_UNDEF && eng->syms[r.sym_idx].bind != STB_WEAK;', 'eng->syms[r.sym_idx].shndx == SHN_UNDEF;'),
    ('mark-stays', E, '            insn[0] &= 0xFEu;\n', ''),
    ('never-settled', E, '        if (BUSTER_UNLIKELY(eng->null_tests != 0u))\n', '        if (false)\n'),
    ('loads-zero', E, '(uint8_t)(0xC0u | (insn[2] >> 3 & 7u)), 1u, 0u, 0u, 0u };', '(uint8_t)(0xC0u | (insn[2] >> 3 & 7u)), 0u, 0u, 0u, 0u };'),
    ('wrong-register', E, '{ (uint8_t)(0x48u | (insn[0] >> 2 & 1u)), 0xC7u,', '{ 0x48u, 0xC7u,'),
    ('relocation-stays', E, '        kept += one ? 0u : 1u;\n    }\n    eng->reloc_count = kept;\n', '        kept += 1u;\n    }\n    eng->reloc_count = kept;\n'),
    ('objects-too', E, ' && (sym->type == STT_NOTYPE || sym->type == STT_FUNC))', ')'),
    ('settled-late', E, None, None),
]
def sh(cmd, **k): return subprocess.run(cmd, shell=True, capture_output=True, text=True, **k)
def checks(name):
    D = S + '/t/dead/md'
    os.makedirs(D, exist_ok=True)
    r = sh(f'{S}/t/mkc.sh {T} {D} cc')
    if r.returncode != 0: return 'does not compile: ' + (r.stderr + r.stdout)[-300:]
    cc = D + '/buster-wf-cc'
    said = []
    V = T + '/tests/wavefront/values/function_truth'
    r = sh(f'cd {D} && rm -f t.o t.x && {cc} -w -c {V}.c -o t.o && clang -w -std=gnu17 {V}_main.c t.o -o t.x && ./t.x > t.txt; clang -w -std=gnu17 {V}.c {V}_main.c -o r.x && ./r.x > r.txt; cmp t.txt r.txt')
    if r.returncode != 0: said.append('function_truth')
    r = sh(f'{S}/t/dead/gates --fixture references {cc} clang {S}/bin/c1/buster-wf-opt', cwd=T)
    if r.returncode != 0: said.append('references (%d)' % (r.stdout + r.stderr).count('named: '))
    r = sh(f'cd {D} && {S}/t/dead/objcheck t.o')
    if r.returncode != 0: said.append('objcheck')
    r = sh(f'{S}/bin/wf_slot3 --cc {cc} --all {V}.c')
    bad = [l.split('\t')[2] for l in r.stdout.split('\n') if l.count('\t') >= 3 and l.split('\t')[3] == 'differs']
    if bad: said.append('equiv (%d: %s)' % (len(bad), bad[0]))
    r = sh(f'{S}/t/dead/run.sh mut 1 12 60 {cc}')
    if ': 0 wrong, 0 refused' not in r.stdout: said.append('random (' + r.stdout.strip().split('\n')[-1].split(': ')[-1].split(', of')[0] + ')')
    return ', '.join(said) if said else 'NOT NOTICED'
def main():
    shutil.rmtree(T, ignore_errors=True)
    os.makedirs(T)
    sh(f'git -C {S}/named ls-files | (cd {S}/named && tar -c -T -) | tar -x -C {T}')
    r = sh(f'clang -std=c17 -O2 -Isrc tools/wavefront/wf_gates.c -o {S}/t/dead/gates -lm && clang -std=c17 -O2 -Isrc tools/wavefront/wf_objcheck.c -o {S}/t/dead/objcheck -lm', cwd=T)
    if r.returncode != 0: print(r.stderr[-2000:]); return 1
    only = sys.argv[1:]
    if not only: print('%-20s %s' % ('as it is', checks('as it is')), flush=True)
    for name, path, old, new in M:
        if only and name not in only: continue
        p = T + '/' + path
        text = open(p).read()
        if name == 'settled-late':  # behind the folding of local addresses
            old = '''        if (BUSTER_UNLIKELY(eng->null_tests != 0u))
        {
            wf_settle_null_tests(eng);
        }
'''
            assert text.count(old) == 1
            changed = text.replace(old, '')
            behind = '        if (BUSTER_UNLIKELY((eng->outside_fns | eng->attr_weak_count | eng->pragma_weak_count) != 0u))\n'
            assert changed.count(behind) == 1
            changed = changed.replace(behind, old + behind)
        else:
            assert text.count(old) == 1, (name, text.count(old))
            changed = text.replace(old, new)
        open(p, 'w').write(changed)
        print('%-20s %s' % (name, checks(name)), flush=True)
        open(p, 'w').write(text)
    return 0
sys.exit(main())
