import os,random,re,shutil,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
R='/home/user/buster'; S='/tmp/claude-0/s/230743374866/scratchpad'
flags=open(S+'/zen5.flags','rb').read().split(b'\0'); flags=[f.decode() for f in flags if f]
vec=open(R+'/src/buster/compiler/c_wavefront_opt_vec.h').read()
enc=open(R+'/src/buster/compiler/c_wavefront_opt_enc.c').read()
random.seed(int(sys.argv[1]) if len(sys.argv)>1 else 1)
rows=[l for l in vec.split('\n') if l.startswith('    X(') and l.rstrip().endswith('\\')]
muts=[]
def row_mut(kind,cond,change,count):
    c=[l for l in rows if cond(l)]
    for l in random.sample(c,min(count,len(c))):
        n=change(l)
        assert n!=l,(kind,l)
        name=re.match(r'    X\((\w+)',l).group(1)
        muts.append(('%s %s'%(kind,name),'vec',vec.replace(l,n,1)))
def f(l): return [x.strip() for x in l[l.index('(')+1:l.rindex(')')].split(',')]
def sub(a,b): return lambda l:l.replace(a,b,1)
row_mut('opcode',lambda l:True,lambda l:re.sub(r'0x([0-9A-F]{2})',lambda m:'0x%02X'%(int(m.group(1),16)^1),l,count=1),10)
dq=lambda l:re.search(r'X\(\w+(_D|_Q|_PS|_PD|DD|DQ|QD|QQ),',l)
row_mut('W',lambda l:dq(l) and 'WF_VP_W |' in l,sub('WF_VP_W | ',''),6)
row_mut('W added',lambda l:dq(l) and 'WF_VP_W' not in l.split('WF_VF')[0] and 'K_' not in l and re.search(r'X\(\w+(_D|_PS|DD|QD),',l),lambda l:l.replace('WF_VP_ALL','WF_VP_W | WF_VP_ALL',1).replace('WF_VP_32_64','WF_VP_W | WF_VP_32_64',1),6)
row_mut('F->BW',lambda l:'WF_VF_F,' in l,sub('WF_VF_F,','WF_VF_BW,'),4)
row_mut('BW->F',lambda l:'WF_VF_BW,' in l,sub('WF_VF_BW,','WF_VF_F,'),4)
row_mut('DQ->F',lambda l:'WF_VF_DQ,' in l,sub('WF_VF_DQ,','WF_VF_F,'),2)
row_mut('VBMI->BW',lambda l:'WF_VF_VBMI,' in l,sub('WF_VF_VBMI,','WF_VF_BW,'),2)
row_mut('VBMI2->VBMI',lambda l:'WF_VF_VBMI2,' in l,sub('WF_VF_VBMI2,','WF_VF_VBMI,'),2)
row_mut('swap added',lambda l:' WF_VX_I,' in l and 'WF_VS_BIN' in l and 'WF_VP_0F |' in l,sub(' WF_VX_I,',' WF_VX_IS,'),3)
row_mut('swap lost',lambda l:' WF_VX_IS,' in l and 'WF_VP_0F |' in l,sub(' WF_VX_IS,',' WF_VX_I,'),3)
row_mut('AVX2 for AVX',lambda l:' WF_VX_I,' in l,sub(' WF_VX_I,',' WF_VX_I2,'),2)
row_mut('no VEX',lambda l:re.search(r' WF_VX_(I|IS|I2|S|D),',l),lambda l:re.sub(r' WF_VX_(I|IS|I2|S|D),',' 0,',l,count=1),4)
row_mut('merge only',lambda l:'WF_VM_ANY' in l,sub('WF_VM_ANY','WF_VM_MERGE'),3)
row_mut('may zero',lambda l:'WF_VM_MERGE' in l,sub('WF_VM_MERGE','WF_VM_ANY'),3)
row_mut('may mask',lambda l:'WF_VM_NONE' in l,sub('WF_VM_NONE','WF_VM_ANY'),6)
row_mut('needs no mask',lambda l:'WF_VM_NEEDED' in l,sub('WF_VM_NEEDED','WF_VM_MERGE'),2)
row_mut('no repeat',lambda l:'WF_VT_WHOLE_R' in l,sub('WF_VT_WHOLE_R','WF_VT_WHOLE'),2)
row_mut('repeat',lambda l:'WF_VT_WHOLE,' in l,sub('WF_VT_WHOLE,','WF_VT_WHOLE_R,'),2)
row_mut('half unit',lambda l:'WF_VT_WHOLE' in l,sub('WF_VT_WHOLE','WF_VT_HALF'),4)
row_mut('quarter unit',lambda l:'WF_VT_HALF,' in l,sub('WF_VT_HALF,','WF_VT_QUARTER,'),3)
row_mut('unit 4->8',lambda l:'WF_VT_4,' in l,sub('WF_VT_4,','WF_VT_8,'),3)
row_mut('unit 1->2',lambda l:'WF_VT_1,' in l,sub('WF_VT_1,','WF_VT_2,'),2)
row_mut('no immediate',lambda l:'BUSTER_WF_VE_IMM' in l,sub('BUSTER_WF_VE_IMM','0'),3)
row_mut('extension',lambda l:'VE_IMM | 6' in l or 'VE_IMM | 2' in l,lambda l:l.replace('| 6)','| 4)').replace('| 2)','| 6)'),2)
row_mut('VEX.L',lambda l:'BUSTER_WF_VE_LONG |' in l,sub('BUSTER_WF_VE_LONG | ',''),2)
row_mut('mask size rule',lambda l:'WF_VZ_PLAIN' in l,sub('WF_VZ_PLAIN','WF_VZ_DQ'),2)
row_mut('16 bytes lost',lambda l:'WF_VP_ALL' in l,sub('WF_VP_ALL','WF_VP_32_64'),2)
def e(name,a,b,cnt=1):
    assert enc.count(a)==cnt,(name,enc.count(a))
    muts.append((name,'enc',enc.replace(a,b,1)))
e('gather into its index','            wrong |= _mm512_mask_cmpeq_epi8_mask(k_lanes & ~k_r1, reg, index);\n','')
e('no mask needed',' | (k_needed & ~k_masked)','')
e('zero to memory','(~k_masked | k_to_mem | ','(~k_masked | ')
e('mask on none',' | (k_never & k_masked)','')
e('VL not needed',' & (have_short | ~k_shorter);',';')
e('index bit 4','_mm512_test_epi8_mask(high_v, b10) | k_high_index;\n            __m512i evex3','_mm512_test_epi8_mask(high_v, b10);\n            __m512i evex3')
e('rm bit 4','_mm512_mask_test_epi8_mask(k_index, index, b08) | k_high_rm','_mm512_mask_test_epi8_mask(k_index, index, b08)')
e('longer VEX kept',' | (k_can_evex & k_evex_d8 & ~k_vex_d8)','')
e('no swap','const __mmask64 k_swap = _mm512','const __mmask64 k_swap = 0u & _mm512')
e('no turn','const __mmask64 k_turn = _mm512','const __mmask64 k_turn = 0u & _mm512')
e('three-byte VEX','const __mmask64 k_short_vex = k_two &','const __mmask64 k_short_vex = 0u & k_two &')
e('unit by length','unit = _mm512_mask_add_epi8(unit, _mm512_test_epi8_mask(memory, b10), unit, length_log);','')
e('unit of a repeated element','unit = _mm512_mask_mov_epi8(unit, k_repeat, ','unit = _mm512_mask_mov_epi8(unit, 0u, ')
e('displacement not divided','const uint64_t shortened = k_vi & k_evex & k_d8;','const uint64_t shortened = 0u & k_vi & k_evex & k_d8;')
e('relocation not counted','            nrel += (uint32_t)__builtin_popcountll(k_vi & k_sym);\n','')
e('relocation lost','            w->batch_rm[batch] |= k_vi & k_sym;\n','')
e('last op of a batch','bad = wrong & k_vi;','bad = wrong & k_vi & (UINT64_MAX >> 1);')
e('shift of memory in VEX',' | k_high_index | k_shift_mem;',' | k_high_index;')
e('repeat without memory','k_repeat & (~k_mem | ','k_repeat & (')
e('index beside rip',' | (k_rip & k_index)','')
e('immediate beside a symbol',' | (k_sym & k_imm)','')
e('untied','            wrong |= _mm512_mask_cmpneq_epi8_mask(_mm512_movepi8_mask(routes), dst, src0);\n','')
e('register 40 as dst','_mm512_cmpeq_epi8_mask(_mm512_and_si512(dst, bf8), b28) | ','')
e('register 40 as idx',' | _mm512_cmpeq_epi8_mask(_mm512_and_si512(idx, bf8), b28)','')
e('base class','            wrong |= _mm512_mask_cmpneq_epi8_mask(k_mem, _mm512_and_si512(base, _mm512_set1_epi8((char)0xF0)), zero);\n','')
e('rsp as index','_mm512_mask_cmpeq_epi8_mask(k_index & ~k_lanes, index, b04)','(__mmask64)0u',1) if enc.count('_mm512_mask_cmpeq_epi8_mask(k_index & ~k_lanes, index, b04)')==1 else None
e('no index for lanes',' | (k_lanes & ~k_index)','')
e('last ops not read','(1u << (2u * (n & 3u))) - 1u','0u')
e('scan misses the first number','_mm512_cmpge_epu8_mask(most, ','_mm512_cmpgt_epu8_mask(most, ')
e('scan stops early','for (uint32_t i = 0u; i < (n & ~3u); i += 4u)\n    {\n        most','for (uint32_t i = 0u; i < (n & ~7u); i += 4u)\n    {\n        most')
e('blank stops early','for (uint32_t i = 0u; i < (n & ~3u); i += 4u)\n    {\n        _mm512_storeu','for (uint32_t i = 0u; i < (n & ~7u); i += 4u)\n    {\n        _mm512_storeu')
e('a number past the end','            wrong |= _mm512_testn_epi8_mask(classes, classes); // a number past the list\'s end\n','')
e('half blanked','(__mmask16)(vectors * 3u)','(__mmask16)vectors')
e('rounding of offsets','text += (uint32_t)_mm_extract_epi8(sixteen[k], 15);','text += (uint32_t)_mm_extract_epi8(sixteen[k], 15) + (b == 128u && k == 1u ? 1u : 0u);')
e('class of rm','wrong |= ~k_mem & wf_opt_enc_lacks(','wrong |= 0u & wf_opt_enc_lacks(')
e('class of vvvv','wrong |= (k_v0 | k_v1) & wf_opt_enc_lacks(','wrong |= 0u & wf_opt_enc_lacks(')
e('class of index','wrong |= k_index & wf_opt_enc_lacks(','wrong |= 0u & wf_opt_enc_lacks(')
e('memory rule','            wrong |= _mm512_test_epi8_mask(classes, _mm512_mask_blend_epi8(k_mem, b40, b80));\n','')
e('W of a mask op','k_w = (k_w & ~k_masks) | (k_masks & _mm512_test_epi8_mask(sized, b04));','k_w = k_w & ~k_masks;')
e('branch arrays overlap','(uint32_t*)(void*)w->plain + 3u * n','(uint32_t*)(void*)w->plain + 2u * n')
# Half of them at a time, so that each part takes about a minute.
part=int(sys.argv[2]) if len(sys.argv)>2 else 0; parts=int(sys.argv[3]) if len(sys.argv)>3 else 1
muts=[m for k,m in enumerate(muts) if k%parts==part]
def run(i):
    name,which,text=muts[i]
    d='%s/mut/%d-%d'%(S,part,i); os.makedirs(d+'/buster/compiler',exist_ok=True)
    fn={'vec':'c_wavefront_opt_vec.h','enc':'c_wavefront_opt_enc.c'}[which]
    open(d+'/buster/compiler/'+fn,'w').write(text)
    out=d+'/t'
    c=subprocess.run(['clang','-std=c17','-O1',*flags,'-fno-strict-aliasing','-w','-I'+d,'-I'+R+'/src','-I'+R+'/tools/wavefront',R+'/tools/wavefront/wf_opt_enc_test.c','-o',out,'-lm'],capture_output=True,text=True)
    if c.returncode!=0: r='BUILD FAILED '+c.stderr[:200]
    else:
        t=subprocess.run([out,'--self-test','--quiet'],capture_output=True,text=True)
        r='caught' if t.returncode!=0 else 'SURVIVED'
        why=(t.stderr.strip().split('\n') or [''])[0][:120]
        r=r+' '+why if t.returncode!=0 else r
    shutil.rmtree(d)
    return name,r
with ThreadPoolExecutor(4) as ex: res=list(ex.map(run,range(len(muts))))
bad=[r for r in res if not r[1].startswith('caught')]
print(len(res),'faults,',len(res)-len(bad),'caught')
for n,r in bad: print('  ',n,':',r)
if '-v' in sys.argv:
    for n,r in res: print(n,'|',r)
