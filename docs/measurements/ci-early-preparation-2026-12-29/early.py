import json,subprocess,datetime as d
from concurrent.futures import ThreadPoolExecutor as E
T=lambda s:d.datetime.strptime(s,'%Y-%m-%dT%H:%M:%SZ')
def api(p): return json.loads(subprocess.run(['gh','api',p],capture_output=True,text=True).stdout)
med=lambda v:sorted(v)[len(v)//2]
def one(r):
    js=[]
    for pg in (1,2):
        x=api(f'repos/buster14a/buster/actions/runs/{r}/jobs?per_page=100&page={pg}')['jobs']; js+=x
        if len(x)<100: break
    js=[j for j in js if j['conclusion'] not in ('skipped',None)]; t0=min(T(j['created_at']) for j in js); S=lambda x:(T(x)-t0).total_seconds()
    pick=lambda k:[j for j in js if j['name'].startswith(k)]
    ch,ev,po=pick('changes'),pick('Reuse evidence'),pick('Measurement storage policy'); pr=pick('prepare-hosted-tools')
    it=[j for j in js if ('Vector draw 1, candidate' in j['name'] or 'v3-' in j['name'])]
    if not (ch and ev and po and pr and it): return None
    ends=[S(x[0]['completed_at']) for x in (ch,ev,po)]
    shift=min(S(j['created_at']) for j in pr)            # when the preparation could be created, now 0
    prep=max(S(j['completed_at']) for j in pr)
    made=min(S(j['created_at']) for j in it); gap=made-max(ends+[prep])
    new=max(ends+[prep-shift])+gap
    return made,new,prep,prep-shift,ends[2]
for ev in ('pull_request','merge_group'):
    rs=[r['id'] for r in api(f'repos/buster14a/buster/actions/runs?event={ev}&status=success&per_page=100')['workflow_runs'] if r['path'].endswith('9700x.yml')][:30]
    with E(10) as e: R=[x for x in e.map(one,rs) if x]
    print(f"{ev}: {len(R)} runs; the gates' jobs are made at {med([x[0] for x in R]):.0f} s, would be at {med([x[1] for x in R]):.0f} s; earlier by {med([x[0]-x[1] for x in R]):.0f} s (from {min(x[0]-x[1] for x in R):.0f} to {max(x[0]-x[1] for x in R):.0f}); preparation ends at {med([x[2] for x in R]):.0f}, would at {med([x[3] for x in R]):.0f}; policy ends at {med([x[4] for x in R]):.0f}")
