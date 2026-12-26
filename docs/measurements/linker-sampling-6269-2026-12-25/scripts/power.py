import re,math
R='/tmp/claude-0/s/807251852245/scratchpad/rates/'
t={}
for k in (1,2,3):
    for l in open(R+'longer%d.txt'%k):
        c=[x.strip() for x in l.split('|')]
        if len(c)>13 and re.match(r'[a-z_]+-[a-z_]+$',c[1]): t.setdefault(c[1],{})[k]=(float(c[4].rstrip('%'))/100,float(c[13]),float(c[5].split('%')[0]))
noisy=[n for n in t if t[n][1][0]<0.985]
print(len(noisy),"noisy rows:",", ".join(sorted(noisy)))
for name,pick in (("today",lambda n:1),("all rows 2x",lambda n:2),("all rows 3x",lambda n:3),("noisy 2x",lambda n:2 if n in noisy else 1),("noisy 3x",lambda n:3 if n in noisy else 1)):
    p=math.prod(t[n][pick(n)][0] for n in t); cells=sum(t[n][pick(n)][1]*pick(n) for n in t); worst=max(t[n][pick(n)][2] for n in t)
    print("%-12s all 35 pass %3.0f%%, undecided on average %.2f, %3.0f minutes of timing, 1%% slower passes at most in %.1f%%"%(name,100*p,sum(1-t[n][pick(n)][0] for n in t),cells*21.5/60,worst))
