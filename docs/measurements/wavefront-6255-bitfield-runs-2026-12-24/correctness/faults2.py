# Plants one fault at a time in a copy of the sources and says which of the two suites see it.
import subprocess,os,shutil,concurrent.futures as cf
S='/tmp/claude-0/s/400203244481/scratchpad'; R='/home/user/buster'
H='-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5'
B='src/buster/compiler/c_wavefront_base.h';L='src/buster/compiler/c_wavefront_lower.c';C='src/buster/compiler/c_wavefront_c17_cold.c';O='src/buster/compiler/c_wavefront_opt_b1_common.c'
F=[('control',None,'',''),('encode: offset of a part one bit off',B,'8u * bytes : 56u) + bit_off, 65u','8u * bytes : 56u) + (bit_off ^ (bytes == 2u && bit_width == 1u && bit_off < 2u)), 65u'),
('layout: fields side by side differ',L,'uint32_t left = (used < hi ? used : hi) - lo;','uint32_t left = own_end - lo;'),
('layout: a part of 4 past the run',L,'left == 3u && lo + 4u <= hi ? 4u','left == 3u ? 4u')]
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
