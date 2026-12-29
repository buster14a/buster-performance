import json,subprocess,sys,os,datetime as d,collections,statistics as st
from concurrent.futures import ThreadPoolExecutor as E
T=lambda s:d.datetime.strptime(s,'%Y-%m-%dT%H:%M:%SZ')
def api(p): return json.loads(subprocess.run(['gh','api',p],capture_output=True,text=True).stdout)
def runs(ev,since,until=None):
    out=[]
    for pg in range(1,6):
        x=api(f'repos/buster14a/buster/actions/runs?event={ev}&status=success&per_page=100&page={pg}&created=%3E%3D{since}')['workflow_runs']; out+=x
        if len(x)<100: break
    return [r for r in out if r['path'].endswith('9700x.yml') and (until is None or r['created_at']<until)]
def has(c,h): return subprocess.run(['git','-C','/home/user/buster','merge-base','--is-ancestor',c,h],capture_output=True).returncode==0
def one(r):
    js=[]
    for pg in (1,2):
        x=api(f"repos/buster14a/buster/actions/runs/{r['id']}/jobs?per_page=100&page={pg}")['jobs']; js+=x
        if len(x)<100: break
    js=[j for j in js if j['conclusion'] not in ('skipped',None)]; t0=min(T(j['created_at']) for j in js); S=lambda x:(T(x)-t0).total_seconds()
    q=[j for j in js if j['name']=='Integration qualification']; g=[j for j in js if 'Vector draw 1, candidate' in j['name'] or 'v3-' in j['name']]; p=[j for j in js if j['name'].startswith('prepare-hosted-tools / ')]
    if not q or not g or r['run_attempt']!=1: return None
    return dict(id=r['id'],sha=r['head_sha'],at=r['created_at'],check=S(q[0]['completed_at']),gates=min(S(j['created_at']) for j in g),last=max(S(j['completed_at']) for j in g),mins=sum((T(j['completed_at'])-T(j['started_at'])).total_seconds() for j in js)/60,early=min(S(j['created_at']) for j in p)<6)

def cached(r):
    p=f"cache/{r['id']}.json"
    if os.path.exists(p): return json.load(open(p))
    x=one(r); json.dump(x,open(p,'w')); return x
os.makedirs('cache',exist_ok=True)
ev,since,until,out=sys.argv[1:5]
with E(12) as e: json.dump([x for x in e.map(cached,runs(ev,since,until)) if x],open(out,'w'))
print(out,len(json.load(open(out))))
