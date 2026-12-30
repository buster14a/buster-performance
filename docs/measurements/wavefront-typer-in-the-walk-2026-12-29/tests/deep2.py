import subprocess,sys
S='/tmp/claude-0/s/848741719886/scratchpad/'
F={'extent fp':lambda x:'(int)sizeof(char[(int)(1.5 * 2) + (%s ? 3 : 2)])'%x,'extent ?:':lambda x:'sizeof(char[%s ? 3 : 2])'%x,'literal':lambda x:'(int)sizeof((char[%s ? 3 : 2]){0})'%x,'void cast':lambda x:'sizeof(*(1 ? (void*)((long)%s * 0l) : (int*)8))'%x,'generic':lambda x:'_Generic((char(*)[%s])0, char(*)[3]: 3, default: 3)'%x,'types':lambda x:'(__builtin_types_compatible_p(char[%s ? 3 : 2], char[3]) ? 3 : 2)'%x}
for k,f in F.items():
    row=[]
    for n in (10,40,60,80,100,120):
        x='3'
        for _ in range(n): x=f(x)
        r=[]
        for d in sys.argv[1:]:
            open('/dev/shm/d2.c','w').write('int s = %s;\n'%x if k!='extent fp' else 'int f(void) { return %s; }\n'%x)
            try: p=subprocess.run([S+d+'/buster-cc','-w','-c','/dev/shm/d2.c','-o','/dev/shm/d2.o'],capture_output=True,text=True,timeout=4); r.append('ok' if p.returncode==0 else ('no: '+p.stderr.split('error: ')[-1].split('\n')[0][:44]) if p.returncode==1 else 'CRASH%d'%p.returncode)
            except subprocess.TimeoutExpired: r.append('>4s')
        row.append('%d: %s'%(n,' / '.join(r)))
    print('%-10s %s'%(k,' | '.join(row)))
