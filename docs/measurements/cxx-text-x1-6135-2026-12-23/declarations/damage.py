#!/usr/bin/env python3
# Indexes damaged copies of C++ files, and reports crashes, sanitizer errors and hangs (over 20 s). DRIVER is a sanitizer
# build. usage: damage.py DRIVER SEED COUNT FILE... (the damaged files go to ./damaged)
import sys,os,re,random,subprocess,concurrent.futures as cf
drv,seed,count,files=os.path.abspath(sys.argv[1]),int(sys.argv[2]),int(sys.argv[3]),sys.argv[4:]
O=os.path.abspath('damaged'); os.makedirs(O,exist_ok=True)
token=re.compile(r'\s+|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|[A-Za-z_]\w*|\d[\w.\']*|::|->\*?|<=>|<<=?|>>=?|\.\.\.|&&|\|\||[<>=!+*/%&|^-]=|.',re.S)
text={f:[t for t in token.findall(open(f).read()) if not t.startswith('//')] for f in files}
extra='''( ) [ ] { } < > ; , : :: = & && * ... >> namespace inline using typedef template typename class struct enum union extern "C" static constexpr operator friend requires concept auto decltype ~ -> :: <=> [[ ]] alignas ( ) 0 "s" x T A std delete default noexcept virtual explicit const'''.split()
def one(i):
    r=random.Random(seed*1000003+i); f=r.choice(files); t=list(text[f])
    large=len(t)>30000
    if large or r.random()<0.7: # a slice of the file, so that a fault is easy to read
        a=r.randrange(len(t)); t=t[a:a+r.randrange(20,6000 if large else 1500)]
    words=[k for k,x in enumerate(t) if x.strip()]
    for _ in range(r.randrange(1,7)):
        if not words: break
        k=r.choice(words); m=r.randrange(7)
        if m==0: t[k]=' '
        elif m==1: t[k]=t[k]+' '+t[k]
        elif m==2: j=r.choice(words); t[k],t[j]=t[j],t[k]
        elif m==3: t[k]=' '+r.choice(extra)+' '
        elif m==4: t[k]=' '+r.choice(extra)+' '+t[k]
        elif m==5: j=r.choice(words); t[k]=t[k]+' '+' '.join(x for x in t[j:j+r.randrange(1,40)] if x.strip() or x=='\n')
        else: j=r.randrange(1,12); t[k:k+j]=[' ']*len(t[k:k+j])
    # brackets that match, so that the unit gets as far as the index
    pairs={'(':')','[':']','{':'}'}; stack=[]; whole=[]
    for x in token.findall(''.join(t)):
        if x in pairs: stack.append(pairs[x])
        elif x in (')',']','}'):
            if x not in stack: continue
            while stack[-1]!=x: whole.append(' '+stack.pop()+' ')
            stack.pop()
        whole.append(x)
    t=whole+[' '+x+' ' for x in reversed(stack)]
    n=f'{O}/{seed}-{i%64}.cpp'; open(n,'w').write(''.join(t))
    try: p=subprocess.run([drv,'-std='+r.choice(['c++17','gnu++20','c++23']),'-nostdinc','-nostdinc++','--declarations',n],capture_output=True,text=True,errors='replace',timeout=20)
    except subprocess.TimeoutExpired: bad='hang'
    else: bad='' if p.returncode in (0,1) and 'Sanitizer' not in p.stderr and 'runtime error' not in p.stderr else f'rc {p.returncode}: '+' | '.join(l for l in p.stderr.split('\n') if 'ERROR' in l or 'runtime error' in l or re.match(r'\s+#[0-5] ',l))[:900]
    if bad: k=f'{O}/bad-{seed}-{i}.cpp'; open(k,'w').write(''.join(t)); return k,bad
    return None,('accepted' if p.returncode==0 else re.sub(r'\d+','N',re.sub(r'\(.*?\)','',p.stderr.strip().split('\n')[0]))[:70])
import collections,threading
out=collections.Counter(); bads=[]

with cf.ThreadPoolExecutor(4) as ex:
    # 64 names are reused: hand out the work in blocks, so that no name is written twice at once
    for s in range(0,count,64):
        for k,b in ex.map(one,range(s,min(count,s+64))):
            if k: bads.append((k,b)); print(k,b,flush=True)
            else: out[b]+=1
print(dict(out),len(bads),'bad')
