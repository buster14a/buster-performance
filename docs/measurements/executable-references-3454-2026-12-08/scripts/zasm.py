import json,subprocess,shlex,sys
wt,out=sys.argv[1],sys.argv[2]
c=json.load(open(wt+'/build/cmake/native/Release/compile_commands.json'))
for e in c:
    if e['file'].endswith('main_unit_dynamic.c'):
        a=shlex.split(e['command']); b=[]; skip=False
        for x in a:
            if skip: skip=False; continue
            if x=='-o': skip=True; continue
            if x=='-c': continue
            if x.startswith('-march='): x='-march=znver5'
            if x.startswith('-g') or x.startswith('-flto'): continue
            b.append(x)
        b+=['-S','-o',out]
        r=subprocess.run(b,cwd=e['directory'],capture_output=True,text=True)
        print(r.returncode, r.stderr[-300:])
