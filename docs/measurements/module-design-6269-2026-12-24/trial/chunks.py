# Cuts a C file into its top-level pieces: directives, and definitions with the comments before them, each with the
# conditions (#if ...) around it.
import re
class Chunk:
    __slots__=('file','first','last','lines','kind','cond','names','lead')
    # lead: how many of the lines are comments and blanks before the piece itself
def strip(lines):
    # code without comments, strings and characters; keeps the lines
    out=[]; block=False
    for l in lines:
        r=[]; i=0; n=len(l)
        while i<n:
            if block:
                j=l.find('*/',i)
                if j<0: i=n
                else: block=False; i=j+2; r.append(' ')
            elif l.startswith('//',i): i=n
            elif l.startswith('/*',i): block=True; i+=2
            elif l[i] in '"\'':
                q=l[i]; j=i+1
                while j<n and l[j]!=q: j+=2 if l[j]=='\\' else 1
                r.append(q+q); i=j+1
            else: r.append(l[i]); i+=1
        out.append(''.join(r))
    return out
def cut(path,text=None):
    starts=[]
    L=(text if text is not None else open(path).read()).split('\n')
    if L and L[-1]=='': L.pop()
    S=strip(L); out=[]; cond=[]; i=0; n=len(L); lead=None
    def emit(a,b,kind,c,lead):
        k=Chunk(); k.file=path; k.first=a+1; k.last=b+1; k.lines=L[lead if lead is not None else a:b+1]; k.kind=kind; k.cond=tuple(c); k.names=[]; k.lead=a-(lead if lead is not None else a); out.append(k)
    def directive_end(j):
        while j+1<n and L[j].rstrip().endswith('\\'): j+=1
        return j
    while i<n:
        s=S[i].strip()
        if not s:
            # comments directly before a piece belong to it; a blank line ends them
            if L[i].strip(): lead=i if lead is None else lead
            else: lead=None
            i+=1; continue
        if s.startswith('#'):
            j=directive_end(i); d=re.sub(r'^#\s*','',s)
            if re.match(r'(if|ifdef|ifndef)\b',d): cond.append([(L[i:j+1],)]); starts.append((i,lead)); lead=None
            elif re.match(r'(elif|else)\b',d): cond[-1]=cond[-1]+[(L[i:j+1],)]; lead=None
            elif d.startswith('endif'): cond.pop(); starts.pop(); lead=None
            else:
                kind=re.match(r'\w*',d).group(0); emit(i,j,kind,[tuple(map(lambda x:tuple(x[0]),c)) for c in cond],lead); lead=None
            i=j+1; continue
        # a definition or declaration: up to a ; or a } at depth 0
        depth=0; j=i; inner=0; depths=[]; start=i; again=False; tried=False; c0=[tuple(map(lambda x:tuple(x[0]),c)) for c in cond]
        while True:
            t=S[j].strip()
            if t.startswith('#'):
                e=directive_end(j); d=re.sub(r'^#\s*','',t)
                if re.match(r'(if|ifdef|ifndef)\b',d): inner+=1; depths.append(depth)
                elif d.startswith('endif'):
                    if inner==0: again=True
                    inner-=1; depths=depths[:-1]
                elif re.match(r'(elif|else)\b',d) and inner==0: again=True
                elif re.match(r'(elif|else)\b',d): depth=depths[-1]
                if again:
                    # the condition around the beginning ends inside: the piece begins with the condition
                    if tried: raise SystemExit('%s:%d: conditions cross the definition from line %d'%(path,j+1,i+1))
                    i,lead=starts.pop(); cond.pop(); depth=0; inner=0; depths=[]; j=i; start=i; again=False; tried=True
                    c0=[tuple(map(lambda x:tuple(x[0]),c)) for c in cond]; continue
                j=e+1; continue
            for ch in t:
                if ch in '({[': depth+=1
                elif ch in ')}]': depth-=1
            if depth==0 and inner==0 and (t.endswith(';') or t.endswith('}')):
                # `}` of a struct is followed by a name or a ; on its line in this style
                break
            j+=1
            if j>=n:
                j=n-1; break  # a macro's use at the end
        emit(i,j,'code',c0,lead); lead=None; i=j+1
    return out
if __name__=='__main__':
    import sys,collections
    for p in sys.argv[1:]:
        c=cut(p); print(p.split('/')[-1],len(c),dict(collections.Counter(x.kind for x in c)))
