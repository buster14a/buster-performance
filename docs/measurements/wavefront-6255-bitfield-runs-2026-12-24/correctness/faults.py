# Plants one fault at a time in a copy of the sources and says which of the two suites see it.
import subprocess,os,shutil,concurrent.futures as cf
S='/tmp/claude-0/s/400203244481/scratchpad'; R='/home/user/buster'
H='-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5'
B='src/buster/compiler/c_wavefront_base.h';L='src/buster/compiler/c_wavefront_lower.c';C='src/buster/compiler/c_wavefront_c17_cold.c';O='src/buster/compiler/c_wavefront_opt_b1_common.c'
F=[('control',None,'',''),
('decode: parts seen as a part',B,'return off + wf_ty_bf_width(t) > 64u ? 56u','return off + wf_ty_bf_width(t) > 72u ? 56u'),
('decode: bytes of 4 as 2',B,': base >> 3;',': base >> (base == 32u ? 4u : 3u);'),
('layout: limit one byte late',L,'const uint32_t limit = behind != 0u ? fields[behind].byte_off : end;','const uint32_t limit = (behind != 0u ? fields[behind].byte_off : end) + 1u;'),
('layout: run from the unit',L,'(unit < fr->run_begin || unit_end > limit)','(unit_end > limit)'),
('layout: no end at a zero width',L,'if (bw == 0u && fr->run_end != 0u)','if (bw == 0u && fr->run_end == 1u)'),
('layout: always narrow',L,'if (!wf_ty_bf_is_narrow(ty) && (unit < fr->run_begin || unit_end > limit))','if (!wf_ty_bf_is_narrow(ty) && ty != 0u)'),
('layout: first bit off by the part',L,'const uint32_t bit = (own - at) * 8u + (wf_ty_bf_off(ty) & 7u);','const uint32_t bit = (wf_ty_bf_off(ty) & 7u);'),
('-O0: 7 bytes loaded as 4 and 1',C,'const uint32_t last = bytes == 7u ? 2u : ','const uint32_t last = '),
('-O0: store parts from the unit',C,'const int32_t part_disp = disp + (int32_t)at;','const int32_t part_disp = disp + (int32_t)(at & ~1u);'),
('B1: load parts one early',O,'cur = wide;\n        at += 1u << log2;','cur = wide;\n        at += total == 3u ? 1u : 1u << log2;'),
('B1: unit store for narrow',O,'if (wf_ty_bf_is_narrow(lty))','if (wf_ty_bf_is_narrow(lty) && wf_ty_bf_bytes(lty) != 2u)')]
def one(i):
    n,f,a,b=F[i]; d='%s/flt/%d'%(S,i); shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
    shutil.copytree(R+'/src',d+'/src'); shutil.copytree(R+'/tools/wavefront',d+'/tools/wavefront')
    if f:
        s=open(d+'/'+f).read(); assert s.count(a)>=1,(n,s.count(a)); open(d+'/'+f,'w').write(s.replace(a,b,1))
    r=[]
    for src,o,args,key in (('wf_driver.c','drv','--test','bit-field of|wf_test_bit_field'),('wf_opt_b1_test.c','b1','--op-families',r'\[bit-fields\]')):
        p=subprocess.run('cd %s && clang %s -O0 -w -fno-strict-aliasing -fno-pie -Isrc tools/wavefront/%s -o %s -no-pie -lm && (timeout 50 ./%s %s 2>&1 | grep -E "%s" | head -1)'%(d,H,src,o,o,args,key),shell=True,capture_output=True,text=True)
        t=(p.stdout+p.stderr[-200:]).strip(); r.append('FOUND' if 'FAIL' in t else 'passes' if t else 'nothing printed')
    shutil.rmtree(d); return '%-36s -O0 suite: %-16s B1 suite: %s'%(n,r[0],r[1])
with cf.ThreadPoolExecutor(4) as ex:
    for x in ex.map(one,range(len(F))): print(x,flush=True)
