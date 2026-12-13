import re,sys
path,lo,hi=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
files={}; cur=None; f=False; out=[]; lastlabel=None
for line in open(path):
    m=re.match(r'\s*\.file\s+(\d+)\s+"([^"]*)"(?:\s+"([^"]*)")?',line)
    if m: files[m.group(1)]=(m.group(3) or m.group(2)).split('/')[-1]; continue
    if line.startswith('asm_assemble:'): f=True; continue
    if f and line.startswith('.Lfunc_end'): break
    if not f: continue
    m=re.match(r'\s*\.loc\s+(\d+)\s+(\d+)',line)
    if m: cur=(files.get(m.group(1)),int(m.group(2))); continue
    if re.match(r'^\.LBB\S+:',line): lastlabel=line.rstrip(); continue
    if line.startswith('\t') and re.match(r'\t[a-z]',line) and cur and cur[0]=='assembler.c' and lo<=cur[1]<=hi:
        if lastlabel: print(lastlabel); lastlabel=None
        print(cur[1], line.rstrip())
    elif line.startswith('\t') and re.match(r'\t[a-z]',line):
        lastlabel=None
