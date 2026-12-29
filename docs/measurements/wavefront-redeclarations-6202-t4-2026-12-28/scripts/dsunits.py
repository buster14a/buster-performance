# dsunits.py FILE BINDIR: units of a worker, `NAME|valid or invalid|clause|output|unit`, against clang, gcc and both drivers
import subprocess,sys,tempfile
D=tempfile.mkdtemp(dir='/dev/shm'); B=sys.argv[2]; import atexit,shutil; atexit.register(shutil.rmtree,D,True)
def run(c,t,n):
    open(D+'/u.c','w').write(t); r=subprocess.run(c+['-w','-c',D+'/u.c','-o',D+'/o%d'%n],capture_output=True,text=True)
    if r.returncode: return 'NO '+(r.stderr.split('error: ')+['?'])[1].split('\n')[0][:70]
    if subprocess.run(['clang',D+'/o%d'%n,'-o',D+'/x%d'%n],capture_output=True).returncode: return 'NOLINK'
    try: return subprocess.run([D+'/x%d'%n],capture_output=True,text=True,timeout=5).stdout.strip()
    except subprocess.TimeoutExpired: return 'TIME'
n=wrong=ours=gap=0
for l in open(sys.argv[1]):
    f=l.rstrip('\n').strip('`').split('|',4)
    if len(f)<5 or f[1].strip() not in ('valid','invalid'): continue
    n+=1; t=f[4].strip().strip('`').replace('\\n"','\x01').replace('\\n','\n').replace('\x01','\\n"')+'\n'
    v=[run(c,t,k) for k,c in enumerate((['clang','-std=c17','-pedantic-errors'],['gcc','-std=c17','-pedantic-errors'],[B+'/buster-cc','-std=c17'],[B+'/buster-opt','-std=c17','--wf-opt','-O2']))]
    ok=lambda x:x[:2]!='NO' or x=='NOLINK'
    said=f[1].strip()=='valid'
    if (ok(v[0]),ok(v[1]))!=(said,said) or (said and (v[0]!=f[3].strip() or v[1]!=v[0])): wrong+=1; print('CLAIM',f[0],f[1],f[3],v[:2],'| ours',v[2:]); 
    if ok(v[0])==ok(v[1]) and any(ok(x)!=ok(v[0]) or (ok(v[0]) and x!=v[0]) for x in v[2:]): ours+=1; print('OURS',f[0],v); print('   ',t.strip()[:400])
print(n,'units,',wrong,'claims that clang and gcc do not confirm,',ours,'where a driver differs from both')
