import subprocess,re,sys
S='/tmp/claude-0/s/848741719886/scratchpad/'; D=sys.argv[1]
O='#define OV __attribute__((overloadable))\nint OV h(int); double OV h(double); int OV h(int, int); int p(int);\n'
g=['gdb','-q','-batch','-ex','set breakpoint pending on','-ex','break wf_type_walk_expr','-ex','ignore 1 100000000','-ex','run','-ex','info breakpoints','--args',S+D+'/buster-cc','-w','-c','ov.c','-o','ov.o']
for nm,o,c in (('direct','h(',')'),('(h)()','(h)(',')'),('(&h)()','(&h)(',')'),('((h))()','((h))(',')'),('(h)(1, )','(h)(1, ',')'),('p((h)())','p((h)(','))'),('h((&h)())','h((&h)(','))'),('ordinary','p(',')')):
    r=[]
    for n in (8,16,32,48):
        open('ov.c','w').write(O+'int f(int x) { return sizeof('+o*n+'x'+c*n+'); }\n'); a=subprocess.run(g,capture_output=True,text=True).stdout; m=re.search(r'already hit (\d+)',a); r.append('%d: %s'%(n,m[1] if m else a[-80:]))
    print(nm,'walks |',' | '.join(r))
