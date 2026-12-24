# check.py EXPECTED LIST.tsv MD: the planted cases against what the counter says of them
import sys,re
fn={}; ps={}; fields={}
for l in open(sys.argv[2]):
    v=l.rstrip('\n').split('\t')
    if v[0]=='FN': fn[v[2]]=(v[3],v[4].split('=')[1],[int(x) for x in v[6].split('=')[1].split('/')],v[9],[int(x) for x in v[7].split('=')[1].split('/')])
    if v[0]=='PARAM': ps.setdefault(v[2],[]).append((v[5].replace('?','-'),v[6].replace('?','-')))
    if v[0]=='FIELD': fields[v[2],v[3],v[4]]=(v[5],v[6])
bad=n=0
def need(ok,what):
    global bad,n
    n+=1
    if not ok: bad+=1; print('WRONG',what)
for l in open(sys.argv[1]):
    if l[0]=='#': continue
    a,b,c=re.split(r' \|(?: |$)',l.rstrip('\n'),maxsplit=0)[0:3] if l.count(' | ')==2 else (l.split(' | ')[0],'',l.rstrip('\n').split('| ')[-1])
    f,kind,sites=a.split(); got=fn[f]
    need((kind,sites)==got[:2],(f,'kind',got))
    want=[]
    for w in b.split():
        h=w.split('/'); want.append(tuple(h))
    need(want==ps.get(f,[]),(f,'parameters',want,ps.get(f)))
    need([x=='yes' for x in c.split('/')]==[x>0 for x in got[2]],(f,'rows',c,got[2]))
need('never_called' not in fn and 'dead_caller' not in fn,'functions that nothing calls have no code')
need(fn['ret_const'][3]=='ret=7/7','ret_const'); need(fn['ret_nonnull'][3].endswith('/&data_a+0|&data_b+0'),'ret_nonnull')
need(fn['ret_two'][3].endswith('/0|1'),'ret_two'); need(fn['ret_maybe'][3]=='ret=?/?','ret_maybe')
need(fn['ret_early'][3]=='ret=5|6/5|6','ret_early')
need(fn['below'][2]==[14,14],('below: the parameter, the constant, the test and the branch, and the 10 rows of the other way',fn['below'][2]))
need(fn['below_unsigned'][2]==[6,6],('below_unsigned: the same four and the 2 rows of the one call',fn['below_unsigned'][2]))
need(fields[('by_value','0','+8:8')]==('5','5'),'by_value'); need(fields[('two_ints','0','+4:4')]==('9','9'),'two_ints')
need(fn['loops'][4]==[601,601],'loops: 6 rows two loops deep and the test one, 601'); need(fn['user'][2][1]>fn['user'][2][0]>0,'user: results')
t=open(sys.argv[3]).read()
m=re.search(r'\| callbacks \| fixed point .*\| (\d+) \(\d+\) \| (\d+) \(\d+\) \|\n',t); need(m and (m[1],m[2])==('3','2'),('three calls through a pointer become direct, two of them of a small function of the unit',m and m.groups()))
need(int(re.search(r'\| callbacks \| shown \| (\d+)',t)[1])>=0,'callbacks')
print(f'{n} checks, {bad} wrong'); sys.exit(bad!=0)
