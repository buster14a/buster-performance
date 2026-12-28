# onlyops.py IN OUT NAME...: the header IN with only these operations of the layer defined
import sys,re
s=open(sys.argv[1]).read(); keep=set(sys.argv[3:])
def f(m): return m.group(0) if m.group(1) in keep else ''
s=re.sub(r'(?m)^#define (_\w+) buster_isa_\w+\n',f,s)
s=re.sub(r'(?m)^#undef (_\w+)\n',f,s)
s=re.sub(r'(?m)^#define (_\w+)\([^\n]*\) (?:[^\n]*\\\n)*[^\n]*\n',f,s)
open(sys.argv[2],'w').write(s)
