import sys,re,subprocess
src=subprocess.run(['clang','-E','-P','-U__clang__','-I/usr/include/csmith',sys.argv[1]],capture_output=True,text=True).stdout
AI='static inline __attribute__((always_inline)) '
src=re.sub(r"(?m)^(static [\w ]+)\n\((\w+)\)\(",r"\1 \2(",src)
defs=[];out=[]
src=re.sub(r"(?m)^(static [\w ]+)\n\((\w+)\)\(",r"\1 \2(",src)
lines=src.split('\n');i=0
while i<len(lines):
    l=lines[i]
    # a definition at column 0
    if re.match(r'^(static|int main)\b',l) and '(' in l and not l.rstrip().endswith(';') and '=' not in l.split('(')[0]:
        j=i
        while lines[j].rstrip()!='}' : j+=1
        defs.append('\n'.join(lines[i:j+1])); i=j+1
    elif re.match(r'^static .*\bfunc_\d+\(.*;\s*$',l): out.append(re.sub(r'^static ',AI,l)); i+=1
    else: out.append(l); i+=1
f=[d for d in defs if re.search(r'^static.*\bfunc_\d+\(',d.split('{')[0])]
o=[d for d in defs if d not in f]
main=[d for d in o if d.startswith('int main')]; o=[d for d in o if not d.startswith('int main')]
ai=lambda d:re.sub(r'^static (?:inline |__inline__ |__inline )?',AI,d)
g='\n'.join(out)+'\n'+'\n'.join(map(ai,o))+'\n'+'\n'.join(map(ai,f[::-1]))+'\n'+'\n'.join(main)+'\n'
open(sys.argv[2],'w').write(g)
