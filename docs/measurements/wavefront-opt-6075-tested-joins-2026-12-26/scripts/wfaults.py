import subprocess,shutil,os,concurrent.futures as cf
R='/home/user/buster-6075'; W='/dev/shm/wf'; f='src/buster/compiler/c_wavefront_opt.c'
s=open(R+'/'+f).read(); i=s.index('// The bits up to and with the first of CLOSE'); j=s.index('// Parse and record file-scope declaration(s)',i)
H=subprocess.run("BUSTER_HOST_ARCH=vector ./build.sh print-host-flags",shell=True,cwd=R,capture_output=True).stdout.decode().split('\0'); H=[h for h in H if h]
F=[('control','',''),
('the last token of a block is skipped','const __mmask64 live = _bzhi_u64(UINT64_MAX, end - at < 64u ? end - at : 64u);','const __mmask64 live = _bzhi_u64(UINT64_MAX, end - at < 63u ? end - at : 63u);'),
('a parenthesis counts twice','parens += skipped == 0u ? 1u : 0u;','parens += skipped == 0u ? 2u : 0u;'),
('a parenthesis counts though it is skipped','parens += skipped == 0u ? 1u : 0u;','parens += 1u;'),
('brackets in parentheses do not matter','const uint64_t skipped = (rest & others & pair) == 0u ? pair : 0u;','const uint64_t skipped = pair;'),
('the first closing one is it','== closed ? before : 0u','>= closed ? before : 0u'),
('every = counts','header = initialized ? header : p;\n                initialized = true;','header = p;\n                initialized = true;'),
('= in brackets counts','else if (outside && kind == WF_TOK_ASSIGN)','else if (kind == WF_TOK_ASSIGN)'),
('a closing one that nothing opened counts','brackets -= brackets != 0u ? 1u : 0u;','brackets -= 1u;'),
('a brace without = is jumped over','else if (kind == WF_TOK_LBRACE && outside && initialized)','else if (kind == WF_TOK_LBRACE && outside)'),
('the jump ends on the brace','next = wf_next_bit(tile->rbrace_b0_mask, p, end) + 1u;','next = wf_next_bit(tile->rbrace_b0_mask, p, end) + 2u;'),
('the first comma in the next block is lost','uint32_t next = at + 64u;','uint32_t next = at + 65u;'),
('the search forgets the blocks before','deeper += (uint64_t)_mm_popcnt_u64(open) - (uint64_t)_mm_popcnt_u64(close);','(void)deeper;'),
('the search skips the last token of a block','const __mmask64 live = _bzhi_u64(UINT64_MAX, limit - at < 64u ? limit - at : 64u);','const __mmask64 live = _bzhi_u64(UINT64_MAX, limit - at < 63u ? limit - at : 63u);'),
('the search ends one behind','at + (uint32_t)_mm_popcnt_u64(upto) - 1u','at + (uint32_t)_mm_popcnt_u64(upto)')]
def run(k):
    n,a,b=F[k]; d='%s%d'%(W,k); shutil.rmtree(d,ignore_errors=True); os.makedirs(d); subprocess.run(['cp','-r',R+'/src',R+'/tools',d],check=True)
    if a: assert s[i:j].count(a)==1,(n,s[i:j].count(a)); open(d+'/'+f,'w').write(s[:i]+s[i:j].replace(a,b)+s[j:])
    r=subprocess.run(['clang']+H+'-O1 -fno-strict-aliasing -fsigned-char -ffp-contract=off -w -Isrc -Itools/wavefront tools/wavefront/wf_opt_test.c -o t -lm'.split(),cwd=d,capture_output=True,text=True)
    if r.returncode: return n,'does not build '+r.stderr[:200]
    r=subprocess.run(['./t','--opt1'],cwd=d,capture_output=True,text=True,timeout=60); l=[x for x in r.stderr.splitlines() if 'decl_item_end' in x]; shutil.rmtree(d)
    return n,('caught: '+l[0][28:130]) if l else 'NOT CAUGHT (exit %d)'%r.returncode
with cf.ThreadPoolExecutor(4) as ex:
    for n,r in ex.map(run,range(len(F))): print('%-44s %s'%(n,r),flush=True)
