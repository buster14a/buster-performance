import subprocess,shutil,os,sys
S='/tmp/claude-0/s/726756211463/scratchpad'; p='/tmp/v-f/src/buster/compiler/c_wavefront_pp.c'
o=open('/tmp/fixwt/src/buster/compiler/c_wavefront_pp.c').read()
i=o.index("static uint32_t wf_pp_skip_call_slow("); c=o.index("static uint32_t wf_pp_skip_call_commas(")
F=[('control',0,'',''),
('lane sums reach one lane only',0,"    before = _mm_add_epi8(before, _mm_bslli_si128(before, 2));\n","" ),
('no lane sums',0,"_mm512_zextsi128_si512(before)","_mm512_setzero_si512()"),
('8-byte step missing',0,"    depth = _mm512_add_epi8(depth, _mm512_bslli_epi128(depth, 8));\n",""),
('commas at any depth',i,"(uint64_t)_mm512_testn_epi8_mask(depth, depth) & ",""),
('first ) ends the call',i,"(uint64_t)_mm512_movepi8_mask(depth) & closes","closes"),
('commas behind the call count',i,"top & (end - 1u)","top"),
('arity never checked in 64',i,"res = fits ? ","res = true || fits ? "),
('comma as last of the 64 lost',i,"top & (end - 1u)","top & (end - 1u) & ~(end >> 1)"),
('fallback: commas behind the last paren lost',c,"        commas += depth == 1u ? (uint32_t)_mm_popcnt_u64(separators & left) : 0u;\n",""),
('fallback: at any depth',c,"commas += depth == 1u ? (uint32_t)_mm_popcnt_u64(separators & left & (paren - 1u)) : 0u;","commas += (uint32_t)_mm_popcnt_u64(separators & left & (paren - 1u));"),
('fallback: first 64 only',c,"q += 64u","q += 65u"),
('fallback: end one off',c,"end + 1u : UINT32_MAX","end + 2u : UINT32_MAX")]
for n,at,a,b in F:
    k=o.index(a,at) if a else 0
    open(p,'w').write(o[:k]+b+o[k+len(a):])
    d=S+'/drvf'; os.makedirs(d,exist_ok=True); shutil.copy(S+'/drv/buster-wf-opt',d)
    r=subprocess.run(['bash',S+'/rel.sh','/tmp/v-f',d+'/buster-wf-cc'],capture_output=True,text=True)
    if 'error' in r.stdout+r.stderr: print(n,'BUILD',(r.stdout+r.stderr)[:300]); continue
    clang=shutil.which('clang')
    r=subprocess.run([S+'/wfe','--fixture','values',d+'/buster-wf-cc',clang],capture_output=True,text=True,cwd='/tmp/fixwt')
    print('%-45s exit %d  %s'%(n,r.returncode,r.stdout.strip().split('\n')[-1][:70]),flush=True)
