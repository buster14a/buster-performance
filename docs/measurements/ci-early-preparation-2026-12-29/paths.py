# Evaluates the jobs' conditions of 9700x.yml before and after the change, for every outcome of the jobs that they need.
import yaml,re,itertools,subprocess,collections
old=yaml.safe_load(subprocess.run(['git','show','origin/main:.github/workflows/9700x.yml'],capture_output=True,text=True).stdout)['jobs']; new=yaml.safe_load(open('.github/workflows/9700x.yml'))['jobs']
class O(dict):
    def __getattr__(s,k): return s.get(k,'')
def ev(x,ctx):
    if isinstance(x,bool): return x
    x=str(x); m=re.fullmatch(r'\s*\$\{\{(.*)\}\}\s*',x,re.S); x=m[1] if m else x
    x=re.sub(r'\binputs\.','inputs.',x); parts=re.split(r"('(?:[^']|'')*')",x)
    for i in range(0,len(parts),2):
        p=parts[i].replace('&&',' and ').replace('||',' or ').replace('!=','<>').replace('!',' not ').replace('<>','!=')
        p=re.sub(r'\bcancelled\(\)','False',p); p=re.sub(r'\balways\(\)','True',p); p=re.sub(r'needs\.([a-z0-9-]+)',lambda m:f"needs['{m[1]}']",p); p=re.sub(r'\.outputs\.([a-z_]+(?:-[a-z]+)+)',lambda m:f".outputs.get('{m[1]}','')",p); p=re.sub(r'\btrue\b','True',p); p=re.sub(r'\bfalse\b','False',p); parts[i]=p
    return eval(''.join(parts),{'github':ctx['github'],'needs':ctx['needs'],'inputs':ctx['inputs'],'contains':lambda a,b:b in a})
def run(jobs,name,ctx,res):
    j=jobs[name]; n=j.get('needs') or []; n=[n] if isinstance(n,str) else n
    c=dict(ctx); c['needs']={k:res.get(k,O(result='skipped',outputs=O())) for k in n}
    cond=j.get('if'); go=ev(cond,c) if cond is not None else True
    if n and (cond is None or not re.search(r'cancelled\(\)|always\(\)',str(cond))) and any(c['needs'][k].result!='success' for k in n): go=False
    w={}
    for k,v in (j.get('with') or {}).items():
        try: w[k]=ev(v,c) if go and isinstance(v,str) and '${{' in v else v
        except NameError as e:
            assert 'matrix' in str(e),(e,v); w[k]=v # of a matrix, which the change doesn't touch
    return bool(go),w
cons=['test','fuzz','wavefront','hosts','prepare-zen5']; diff=0; cases=collections.Counter(); notes=collections.Counter()
for event in ('pull_request','merge_group','push','schedule','workflow_dispatch'):
    for chg,code in (('success','true'),('success','false'),('skipped',''),('failure','')):
        for evi,hosted,hw,bundle in itertools.product(('success','failure'),('run','reused'),('admit','defer'),('host','artifact')):
            for pol,prep in itertools.product(('success','failure'),('success','failure')):
                ctx=dict(github=O(event_name=event,repository_id='1421805693',event=O(pull_request=O(draft=False,labels=[]))),inputs=O(purpose=''))
                base={'changes':O(result=chg,outputs=O(code=code)),'evidence':O(result=evi,outputs=O(hosted=hosted,hardware=hw,bundle=bundle,scope='full')),'policy':O(result=pol,outputs=O())}
                out=[]
                for jobs in (old,new):
                    res=dict(base)
                    for p in [k for k in ('prepare-early','prepare-hosted-tools') if k in jobs]:
                        go,_=run(jobs,p,ctx,res); res[p]=O(result=prep if go else 'skipped',outputs=O({'artifact-name':'tools','wavefront-artifact-name':'wave'}) if go and prep=='success' else O())
                    out.append(({k:run(jobs,k,ctx,res) for k in cons},{p:res[p].result for p in res if p.startswith('prepare')}))
                a,b=out; cases[event]+=1
                same=all(a[0][k][0]==b[0][k][0] and (not a[0][k][0] or a[0][k][1]==b[0][k][1]) for k in cons)
                if not same: diff+=1; print('DIFFERENT',event,chg,code,evi,hosted,hw,bundle,pol,prep,[(k,a[0][k],b[0][k]) for k in cons if a[0][k]!=b[0][k]][:1])
                wasa=any(v!='skipped' for v in a[1].values()); wasb=any(v!='skipped' for v in b[1].values())
                if wasa!=wasb: notes[event,'prepares now' if wasb else 'prepared before']+=1
print(dict(cases),'cases;',diff,'in which a job runs otherwise or gets other inputs'); print('preparations:',dict(notes))
