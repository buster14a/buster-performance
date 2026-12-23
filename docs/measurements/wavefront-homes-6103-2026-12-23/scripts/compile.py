# compile.py DIR: whole compiles, the head's time over main's: each side the mean of two arms of three fresh copies, by placement
import re,sys,glob,statistics as st
d=sys.argv[1]; N={'sqlite':'`sqlite3.c`, `-O2`','lua':"Lua's 33 units, `-O2`",'radbin':'`radbin_main.c`, `-O2`','lnk':'`lnk.c`, `-O2`','sqlite0':'`sqlite3.c`, `-O0`','radbin0':'`radbin_main.c`, `-O0`'}
print('| Input | main | Head | Ratio | At each placement | After another program | main over main |\n| --- | ---: | ---: | ---: | --- | ---: | ---: |')
for u in N:
    rows=[]
    for f in sorted(glob.glob(f'{d}/{u}-*.txt'),key=lambda f:int(re.search(r'-(\d+)\.',f)[1])):
        t=open(f).read(); v={}
        if '\ncopies |' not in t: continue
        for m in re.finditer(r'^  (\w\d) +after itself mean= *([\d.]+) ms \| after other mean= *([\d.]+)',t[t.index('\ncopies |'):],re.M): v[m[1]]=(float(m[2]),float(m[3]))
        rows.append(v)
    q=lambda i:[(v['h1'][i]+v['h2'][i])/(v['m1'][i]+v['m2'][i]) for v in rows]; s=lambda a:st.median((v[a+'1'][0]+v[a+'2'][0])/2 for v in rows); c=[v['m2'][0]/v['m1'][0] for v in rows]
    print('| %s | %.2f ms | %.2f ms | **%.3f** | %s | %.3f | %.3f to %.3f |'%(N[u],s('m'),s('h'),st.median(q(0)),', '.join('%.3f'%x for x in q(0)),st.median(q(1)),min(c),max(c)))
