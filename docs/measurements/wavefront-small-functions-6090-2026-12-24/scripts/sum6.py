# sum5.py DIR: one line a program, each arm to z
import subprocess,re,sys,collections,glob
o=subprocess.run(['python3','-I','/home/user/w/bench2/med6.py']+glob.glob(sys.argv[1]+'/out/run.*.m12.*.txt'),capture_output=True,text=True).stdout
prog=None; d=collections.OrderedDict()
for l in o.split('\n'):
    if l.startswith('run '): prog=l.split()[1]; d[prog]={}
    m=re.match(r'\s+(\w+)\s+([\d.]+) M cycles\s+to \w+: ([\d.]+)',l)
    if m: d[prog][m[1]]=(float(m[2]),float(m[3]))
arms=sorted({a for v in d.values() for a in v},key=lambda a:(a!='m12',a!='pr2m',a!='mg1',a))
print(f'{"":16}',' '.join(f'{a:>7}' for a in arms))
for p,v in d.items(): print(f'{p:16}',' '.join(f'{v[a][1]:7.3f}' if a in v else '      -' for a in arms),f'   main {v["m12"][0]:.0f} M' if 'm12' in v else '')
g=lambda a,ps:__import__('math').exp(sum(__import__('math').log(d[p][a][1]) for p in ps)/len(ps))
lua=[p for p in d if p.startswith('lua')]
if lua: print(f'{"lua":16}',' '.join(f'{g(a,lua):7.3f}' for a in arms))
if lua and 'st' in d and 'rad' in d and 'link' in d:
    print(f'{"MEAN of 4":16}',' '.join(f'{(g(a,lua)*d["st"][a][1]*d["rad"][a][1]*d["link"][a][1])**.25:7.4f}' for a in arms))
print(o.split('\n')[-2])
