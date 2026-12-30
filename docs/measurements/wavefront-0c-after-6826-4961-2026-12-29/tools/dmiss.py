import sys,importlib.util
sp=importlib.util.spec_from_file_location('spmu','tools/spmu.py'); m=importlib.util.module_from_spec(sp); sp.loader.exec_module(m)
for o in sys.argv[2:]:
    f,t=m.load(sys.argv[1],o); print('==',o,'loads %.2fM stores %.2fM l1d %.0fK l2 %.0fK'%(t[1]/1e6,t[2]/1e6,t[6]/1e3,t[7]/1e3))
    for n,v in sorted(f.items(),key=lambda x:-x[1][6])[:22]: print('  %7.1fK l1d %6.1fK l2  %6.2fM loads %5.2fM stores %s'%(v[6]/1e3,v[7]/1e3,v[1]/1e6,v[2]/1e6,n))
