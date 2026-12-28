# The same model with more traffic, to see where it meets what was measured on December 28: finished sweeps took a median of about an hour.
from sim import *
for sw,ot in ((3.6,.20),(5,.25),(6,.30)):
    days=[day(random.Random(s),6,1.0,sweeps=sw,other=ot) for s in range(150)]
    print('== %.1f sweeps an hour, others %.0f%%, load %.2f'%(sw,100*ot,st.mean(sum(sum(h) for _,_,h in d)/39600 for d in days)))
    table('now',[r for d in days for r in run(d,'now')]); table('line',[r for d in days for r in run(d,'line',slots=1,share=4)])
