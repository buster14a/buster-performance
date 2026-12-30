# sizes.py TREE WORK: how many elements each table has whose declaration stands in a header, as clang counts them in a tree that was moved without sizes
import sys,json,re,subprocess,os
TREE,W=sys.argv[1:3]; sizes={}
for f,n in json.load(open(W+'/tables.json')):
    probe=W+'/probe.c'; open(probe,'w').write('#include "%s/%s"\nstatic char (*probe)[sizeof(%s) / sizeof((%s)[0])] = 1.0;\n'%(TREE,f,n,n))
    r=subprocess.run('clang -fsyntax-only -w -Isrc -fwrapv -funsigned-char -march=znver5 -DBUSTER_HOST_STATIC=1'.split()+[probe],cwd=TREE,capture_output=True,text=True)
    m=re.search(r"char \(\*\)\[(\d+)\]",r.stderr)
    if m is None: print('no size of',n,'in',f,r.stderr[:300])
    else: sizes[n]=int(m.group(1))
json.dump(sizes,open(W+'/sizes.json','w'),indent=0,sort_keys=True); print(len(sizes),'sizes')
