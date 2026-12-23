"""Every name that a feature query may be made with: in libstdc++ 13, 14 and 15, libc++ 18, X0's corpus, LLVM's and clang's
headers and the other libraries. Run it, answers.py and emit.py in one directory, with WORK set as libraries/compare.py says.
Writes names.txt, warn.txt and cexpr.txt."""
import os,re
S=os.environ['WORK']
roots=['/usr/include/c++/13','/usr/include/x86_64-linux-gnu/c++/13',S+'/cxx14/usr/include',S+'/cxx15/usr/include',S+'/corpus','/usr/lib/llvm-23/lib/clang/23/include','/usr/lib/llvm-23/include',S+'/root']
names=set(); warn=set(); cexpr=set(); files=0
arg=re.compile(r'\b\w*(?:has|HAS|TRAIT|BUILTIN|ATTRIBUTE|FEATURE)_?\w*\s*\(\s*((?:\w+(?:\s*::\s*\w+)?))\s*[,)]')
w=re.compile(r'\b\w*(?:has|HAS)_\w*(?:WARNING|warning)\w*\s*\(\s*"(-W[^"]*)"')
line=re.compile(r'^[ \t]*#[ \t]*(?:if|elif)\b(?:[^\n\\]|\\.|\\\n)*',re.M|re.S)
reserved=re.compile(r'\b__\w+')
for r in roots:
    for d,_,fs in os.walk(r):
        for f in fs:
            p=os.path.join(d,f)
            try: t=open(p,errors='replace').read()
            except OSError: continue
            files+=1
            names|=set(re.sub(r'\s+','',m) for m in arg.findall(t)); warn|=set(w.findall(t))
            cexpr|=set(re.findall(r'__has_constexpr_builtin\s*\(\s*(\w+)',t))
            for l in line.findall(t): names|=set(reserved.findall(l))
names={n for n in names if re.fullmatch(r'[A-Za-z_]\w*(::[A-Za-z_]\w*)?',n) and len(n)<80}
open('names.txt','w').write('\n'.join(sorted(names))+'\n'); open('warn.txt','w').write('\n'.join(sorted(warn))+'\n'); open('cexpr.txt','w').write('\n'.join(sorted(cexpr))+'\n')
print(files,'files',len(names),'names',len(warn),'warnings',len(cexpr),'constexpr builtins')
