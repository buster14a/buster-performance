# Takes the conditions about BUSTER_UNIT out as if it weren't defined. The lines keep their numbers.
import re,sys,subprocess
def value(k,e):
    v=re.sub(r'//.*','',e); v=v if k=='if' else ('defined(%s)'%v.strip() if k=='ifdef' else '!defined(%s)'%v.strip())
    v=re.sub(r'defined\s*\(\s*BUSTER_UNIT\w*\s*\)|defined\s+BUSTER_UNIT\w*','0',v); v=re.sub(r'BUSTER_IN_UNIT\(\w+\)','0',v); v=re.sub(r'\bBUSTER_UNIT\w*','0',v)
    v=re.sub(r'defined\s*\(\s*(\w+)\s*\)',r'D_\1',v); x=re.sub(r'!(?!=)',' not ',v).replace('&&',' and ').replace('||',' or ')
    ns=sorted(set(re.findall(r'\b[A-Za-z_]\w*',x))-{'not','and','or'}); vals={bool(eval(x,{'__builtins__':{}},{n:(b>>i)&1 for i,n in enumerate(ns)})) for b in range(1<<len(ns))}
    assert len(vals)==1,(k,e); return vals.pop()
for p in sys.argv[1:]:
    L=open(p).read().split('\n'); out=list(L); st=[]
    for i,l in enumerate(L):
        d=re.match(r'\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)',l); dead=any(x[0]=='dead' for x in st)
        if d:
            k,e=d.group(1),d.group(2)
            if k in('if','ifdef','ifndef'):
                if 'BUSTER_UNIT' in e: v=value(k,e); st.append(['live' if v else 'dead','guard',v]); out[i]=''; continue
                st.append(['live','other'])
            elif st and st[-1][1]=='guard':
                out[i]=''
                if k=='else': st[-1][0]='dead' if st[-1][2] else 'live'
                elif k=='endif': st.pop()
                else: v=not st[-1][2] and value('if',e); st[-1][0]='live' if v else 'dead'; st[-1][2]=st[-1][2] or v
                continue
            elif k=='endif':
                if dead: out[i]=''
                st.pop(); continue
        if dead: out[i]=''
    if out!=L: open(p,'w').write('\n'.join(out))
