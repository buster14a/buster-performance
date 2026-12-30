import subprocess,sys,time
S='/tmp/claude-0/s/848741719886/scratchpad/'
F={
'extent':lambda x:'sizeof(char[%s])'%x,
'extent+1':lambda x:'(sizeof(char[(%s) + 1]) - 1)'%x,
'extent ?:':lambda x:'(int)sizeof(char[%s ? 3 : 2])'%x,
'extent fp':lambda x:'(int)sizeof(char[(int)(1.5 * 2) + (%s ? 3 : 2)])'%x,
'literal':lambda x:'(int)sizeof((char[%s ? 3 : 2]){0})'%x,
'typeof cast':lambda x:'(__typeof__(%s))3'%x,
'types':lambda x:'(__builtin_types_compatible_p(char[%s ? 3 : 2], char[3]) ? 3 : 2)'%x,
'constant_p':lambda x:'(__builtin_constant_p(%s) ? 3 : 2)'%x,
'choose':lambda x:'__builtin_choose_expr(%s, 3, 2)'%x,
'generic':lambda x:'_Generic((char(*)[%s])0, char(*)[3]: 3, default: 3)'%x,
'offsetof':lambda x:'((int)__builtin_offsetof(struct { char a[%s]; char b; }, b))'%x,
}
places={'enum':'enum { E = %s }; int s = E;\n','array':'char a[%s];\n','init':'int s = %s;\n','local':'int f(void) { char a[%s]; return sizeof(a); }\n','value':'int f(void) { return %s; }\n'}
for n,f in F.items():
    for pn,pl in places.items():
        row=[]
        for d in (6,10,14,18):
            x='3'
            for _ in range(d): x=f(x)
            open('/dev/shm/nest.c','w').write(pl%x); c=[]
            for drv in sys.argv[1:]:
                t=time.time()
                try: r=subprocess.run([S+drv+'/buster-cc','-w','-c','/dev/shm/nest.c','-o','/dev/shm/nest.o'],capture_output=True,text=True,timeout=4); c.append('%.0f%s'%(1000*(time.time()-t),'' if r.returncode==0 else '!'))
                except subprocess.TimeoutExpired: c.append('>4s')
            row.append('%d: %s'%(d,' / '.join(c)))
        if any(len(t)>9 for t in row) or '!' in ''.join(row): print('%-12s %-6s %s'%(n,pn,' | '.join(row)))
