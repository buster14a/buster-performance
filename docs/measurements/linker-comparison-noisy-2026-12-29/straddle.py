# How often the mean of 18 rows passes a head that is 1% slower in all of them, if a hold favours one build in every row that is timed in it: by the
# schedule of five passes over 35 rows in holds of 95 s, where a hold can end one pass and begin the next. The interval is linker_holds', a fifth wider.
import random,math
random.seed(5); T=2.776; N=40000
def run(cell,common,noise,delta,straddle):
    ok=0
    for _ in range(N//4):
        hold=0; left=95.0; effect=random.gauss(0,common); means=[]
        for p in range(5):
            if not straddle: left=95.0; effect=random.gauss(0,common)
            s=0
            for r in range(35):
                if left<cell: left=95.0; effect=random.gauss(0,common)
                left-=cell
                if r>=17: s+=effect+random.gauss(0,noise)
            means.append(s/18+delta)
        m=sum(means)/5; sd=math.sqrt(sum((x-m)**2 for x in means)/4); ok+= m+1.2*T*sd/math.sqrt(5)<=math.log(1.01)
    return 100*ok/(N//4)
for common in (0,.002,.005,.01): print(f'a hold favours a build by {100*common:.1f}% (one standard deviation): 1% slower passes in {run(7.6,common,.01,math.log(1.01),True):.2f}% where holds straddle passes, {run(7.6,common,.01,math.log(1.01),False):.2f}% where they never do; equal builds {run(7.6,common,.01,0,True):.1f}%')
