import re,sys
# show.py COUNTS DIS LO HI: annotated disassembly range (hex)
cnt={}
for ln in open(sys.argv[1]):
    a,k,c=ln.rstrip('\n').split('\t'); cnt[int(a,16)]=(k,int(c))
lo=int(sys.argv[3],16); hi=int(sys.argv[4],16)
for ln in open(sys.argv[2]):
    m=re.match(r'^\s*([0-9a-f]+):\s*(.*)$',ln.rstrip())
    if m:
        a=int(m.group(1),16)
        if lo<=a<=hi:
            k,c=cnt.get(a,(' ',0)); print('%6x %s %9s %s'%(a,k,c if c else '',m.group(2)))
