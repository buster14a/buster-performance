import json,collections,csv
G='/tmp/claude-0/s/250668133554/scratchpad/gt/';L=lambda f:{x[0]:x for x in json.load(open(G+f))}
nat=L('wf.json');g=L('gcc.json');c=L('clang.json');p=L('p0.json');q=L('q0.json')
M={}
def s(k,v):
    for n in v.split(): M[n]=k
s('#5560 VLA','20040411-1 20221006-1 920929-1 20040811-1 pr43220 vla-dealloc-1')
s('#5560 parameter size expression','pr77767 970217-1 pr22061-1')
s('#5560 VLA in a struct (GNU only)','20020412-1 20040423-1 20041218-2 20070919-1 pr41935 pr82210')
s('NEW asm empty template','20030222-1 990130-1 pr45695 pr43560 pr49279')
s('NEW function alignment','align-3');s('NEW builtin argument side effect','pr85156 va-arg-21')
s('NEW alias of an object','alias-2 alias-3 alias-4');s('NEW label difference','pr70460')
s('NEW nested function','20000822-1 20010209-1 20061220-1 nest-stdar-1 20040520-1 nest-align-1 931002-1 921017-1 pr22061-3 pr22061-4 nestfunc-7 pr103405')
s('#5573 vectors','20050316-1 20050316-2 20050316-3 scal-to-vec1 scal-to-vec2 scal-to-vec3 simd-4')
s('#5590 offsetof','20011121-1');s('#5565 typeof in va_arg','va-arg-22');s('#5830 always_inline','stdarg-4')
s('test relies on undefined behaviour or a builtin','20021127-1 pr34099-2')
s('gcc-only behaviour, clang agrees with Wavefront','bitfld-3 bitfld-5 pr32244-1 pr34971 20230630-2 20230630-4 20031003-1 ieee/fp-cmp-7 medce-1')
s('patch artefact','20030330-1 ieee/copysign1 ieee/copysign2')
s('option dropped by the patch','eeprof-1 20001121-1 20020107-1 930526-1 961223-1 980608-1 loop-2c p18298 restrict-1 unroll-1 va-arg-7 va-arg-8')
R=[];C=collections.Counter();un=[]
for n,x in sorted(nat.items()):
    w=x[2]['wf'];f=p.get(n,[0,0,{'wf':w},[]]);f=q.get(n,f);fw=f[2]['wf'];cause=''
    if w[1]==0: k='pass'
    elif w[0]=='compile':
        k='refused, passes once patched' if fw[1]==0 else ('refused' if fw[0]=='compile' else 'refused, fails once patched')
    else: k='wrong code or link failure'
    if k in('wrong code or link failure','refused, fails once patched'):
        cause=M.get(n,'?')
        if cause=='?': un.append((n,k,fw))
    elif k!='pass': cause=(fw if k=='refused' else w)[2].split('): ')[-1].split('error: ')[-1][:110]
    C[k]+=1;R.append([n,k,cause,'pass' if g[n][2]['gcc'][1]==0 else 'fail','pass' if c[n][2]['clang'][1]==0 else 'fail',' '.join(x[1]),';'.join(f[3])])
print(sum(C.values()),dict(C));print('unmapped',un)
print(collections.Counter((r[2],r[1][:7]) for r in R if r[1] in('wrong code or link failure','refused, fails once patched')).most_common())
print('both refs pass',sum(r[3]==r[4]=='pass' for r in R),'native pass among them',sum(r[3]==r[4]=='pass' and r[1]=='pass' for r in R),'patched pass',sum(r[3]==r[4]=='pass' and r[1]=='refused, passes once patched' for r in R))
print('first refusal by group',collections.Counter(('implicit int' if 'type specifier' in nat[r[0]][2]['wf'][2] else 'undeclared' if 'undeclared function' in nat[r[0]][2]['wf'][2] else 'builtin' if 'unknown builtin' in nat[r[0]][2]['wf'][2] else 'option' if 'unsupported option' in nat[r[0]][2]['wf'][2] else 'other') for r in R if r[1].startswith('refused')))
print('still refused',collections.Counter(r[2] for r in R if r[1]=='refused').most_common(60))
w=csv.writer(open(G+'results.tsv','w'),delimiter='\t',lineterminator='\n');w.writerow('program class cause_or_message gcc_O0 clang_O0 options patch'.split());w.writerows(R)
