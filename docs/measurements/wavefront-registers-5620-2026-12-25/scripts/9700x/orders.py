# orders.py DIR ARM OUT: ARM's Lua from DIR's objects, linked in five random orders (the same ones for every arm), into OUT/ARM.K
import sys,glob,os,random,subprocess
d,arm,out=sys.argv[1:4]; os.makedirs(out,exist_ok=True); names=sorted(os.path.basename(f) for f in glob.glob(d+'/lua_*.o'))
for k in range(5):
    r=random.Random(100+k); x=names[:]; r.shuffle(x); subprocess.check_call(['clang','-no-pie']+[d+'/'+n for n in x]+['-o','%s/%s.%d'%(out,arm,k),'-lm','-ldl'])
