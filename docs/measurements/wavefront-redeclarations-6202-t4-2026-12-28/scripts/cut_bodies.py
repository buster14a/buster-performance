# cut_bodies.py IN.i OUT.c: a preprocessed unit with every function's body cut out, so that single-stepping reaches the end of its declarations
import re,sys
s=open(sys.argv[1]).read(); tok=re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]|.',re.S)
buf=[]; depth=last=0; inbody=False
for m in tok.finditer(s):
    t=m.group(0)
    if t=='{':
        if depth==0:
            inbody=s[max(0,m.start()-200):m.start()].rstrip().endswith(')')
            if inbody: buf.append(s[last:m.start()])
        depth+=1
    elif t=='}':
        depth-=1
        if depth==0 and inbody: buf.append('{ }'); last=m.end(); inbody=False
buf.append(s[last:]); open(sys.argv[2],'w').write(''.join(buf))
