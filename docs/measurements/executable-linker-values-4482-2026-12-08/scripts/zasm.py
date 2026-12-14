import json,subprocess,shlex,sys
wt,unit,out=sys.argv[1],sys.argv[2],sys.argv[3]
c=json.load(open(wt+'/build/cmake/native/Develop/compile_commands.json'))
for e in c:
    if e['file'].endswith(unit):
        a=shlex.split(e['command']); b=[]; skip=False
        for i,x in enumerate(a):
            if skip: skip=False; continue
            if x=='-o': skip=True; continue
            if x in ('-c','-emit-llvm'): continue
            if x=='-Xclang' and i+1<len(a) and a[i+1]=='-disable-llvm-passes': skip=True; continue
            if x.startswith('-march='): x='-march=znver5'
            if x.startswith('-g') or x.startswith('-flto'): continue
            b.append(x)
        b+=['-S','-o',out]
        r=subprocess.run(b,cwd=e['directory'],capture_output=True,text=True)
        print(r.returncode, r.stderr[-300:])
