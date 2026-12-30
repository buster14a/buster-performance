import json,subprocess,sys,os
S=os.environ['S']; R,A=json.load(open('rows.json'))
def rc(c,l):
    open('u.c','w').write(l+'\n'); return min(1,subprocess.run([*c,'-c','u.c','-o','u.o','-w'],capture_output=True).returncode)
for n,L in ((1,R),(0,A)):
    for l in L:
        v=[rc(c,l) for c in (['clang'],['gcc'],[S+'/'+sys.argv[1]+'/buster-cc'],[S+'/'+sys.argv[1]+'/buster-opt','-O2'])]
        if len(set(v))>1 or v[0]!=n: print(n,v,l)
