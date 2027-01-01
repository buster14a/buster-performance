"""Re-read this disposable run using the frozen 7195 Python checkers. Start at the record root."""
from pathlib import Path
import hashlib, csv, json, statistics
from wf_count_aggregate import verify_and_load,parse_manifest
from build_sweeps_index import verify_sweep_dir,ALL8,PADS
from wf_c_analyze import parse_and_validate_both_orders_raw
if not __debug__:
    raise RuntimeError("Run without -O")
def rows(p):
    with p.open() as f:
        return list(csv.DictReader(f,delimiter="\t"))
def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
def digests(p):
    return {f:h for h,f in (ln.split() for ln in p.read_text().splitlines())}
known=digests(Path('trace/binaries.sha256'))
archives = {}
raw = digests(Path('RAW.sha256'))
for line in Path('ARCHIVED.tsv').read_text().splitlines():
    if line.startswith('#'):
        continue
    path, size, blob, commit = line.split('\t')
    assert path not in archives and commit == '2f10dc6b5225d0e21f1d547bcd91206c9f617a09'
    data = Path(path).read_bytes()
    assert len(data) == int(size) and hashlib.sha256(data).hexdigest() == raw[path]
    assert hashlib.sha1(f'blob {size}\x00'.encode() + data).hexdigest() == blob
    archives[path] = blob
assert len(archives) == 302 and archives.keys() == raw.keys()
print('archive entries checked', len(archives))
base_bins = digests(Path('build/A6.sha256'))
trial_bins = digests(Path('build/build.sha256'))
trial_bins.update(digests(Path('build/embed.sha256')))
trial_bins.update(digests(Path('build/ro.sha256')))
def binary(arm, pad):
    path = f'{arm}/p{pad}/buster-cc'
    return base_bins[path] if arm == 'base' else trial_bins[path]
assert binary('base', 0) == known['A6']
for arm in ('live', 'link', 'ro', 'embed'):
    assert binary(arm, 0) == known[arm]

for w in ['sqlite3','shell']:
    fn=rows(Path('trace')/(w+'.tsv'))
    totals={}
    for arm in ['A4R','A5','A6','Batch','Link','Live','RO','Embed']:
        f=arm if arm.startswith("A") else arm.lower()
        pcs=Path('trace')/(f+'.'+w+'.pcs')
        counts = ''.join(Path(f'{pcs}.{i}').read_text() for i in (0, 1)).splitlines()
        assert len(set(s.split()[0] for s in counts))==len(counts)
        totals[arm]=sum(int(l[arm]) for l in fn)
        assert totals[arm]==sum(int(s.split()[1]) for s in counts)
    assert all(r['A6']==r['Embed']==r['RO'] for r in fn)
    assert [r['symbol'] for r in fn if r['A6']!=r['Link']]==['strlen']
    assert all(r['Live']==r['Link'] for r in fn)
    assert sum(int(r['A4R_minus_A6']) for r in fn) == totals['A4R'] - totals['A6']
    assert all(int(r['A4R_minus_A6']) == int(r['A4R']) - int(r['A6']) for r in fn)
    assert all(int(r['A4R_minus_A5']) == int(r['A4R']) - int(r['A5']) for r in fn)
    calls = 145 if w == 'sqlite3' else 150
    assert totals['Link'] - totals['A6'] == 7*calls
    for arm, pointer in [('A6','4387b1'),('link','4397fc'),('live','4397fc'),('ro','4387b1'),('embed','4387b1')]:
        hits = dict(line.split() for line in Path(f'trace/{arm}.{w}.strings').read_text().splitlines())
        assert int(hits[pointer]) == calls
    print(w,'trace deltas', {a:b-totals['A6'] for a,b in totals.items()})
for k in ('link','batch','live','ro','embed','opt0','opt2'):
    d=Path('checks/matrix/ref-'+k)
    meta=json.loads((d/'meta.json').read_text())
    log=d.with_suffix('.log').read_text()
    assert 'CONTROLS OVERALL: PASS (19/19)' in log and 'exit=0 EXACT_MATCH' in log
    if not k.startswith('opt'):
        assert meta['opt_sha256']==known[k] and meta['cc_sha256']==known['A6']
        assert 'Stage 0 independent cross-check: PASS(checked=848' in log
    else:
        assert meta['cc_sha256'] == Path('controls/bins-sha256sums.txt').read_text().splitlines()[0].split()[2]
        assert meta['opt_flag'] == '-O' + k[-1] and meta['opt'].endswith('/as-opt')
    for mode in ('no_w','with_w'):
        tab=rows(d/('results_'+mode+'.tsv'))
        assert len(tab)==len({r['id'] for r in tab})==424
        assert sum(r['cc_rc']=='0' for r in tab)==401
        for r in tab:
            assert r['mode'] == mode and r['flags'].split()[0] == meta.get('opt_flag','-O0')
            assert r['exact_match']=='True' and r['harness_error']=='False'
            assert r['cc_rc'] in ('0','1') and r['cc_obj_exists']==str(1-int(r['cc_rc']))
            for col in ('rc','obj_exists','obj_size','obj_sha256','stdout_sha256','stderr_sha256'):
                assert r['cc_'+col]==r['opt_'+col]
    print('matrix',k,'848 OK')
for k in ('link','live','ro','embed'):
    d=Path('checks/validation')
    base=(d/'link.base.p0').read_bytes()
    assert len(base.splitlines())==9 and base.count(b'\tOK\trc=0\t')==8
    for pad in PADS:
        for a in ('base',k):
            assert (d/(k+'.'+a+'.p'+pad)).read_bytes()==base
    print('preflight',k,'8 x 8 OK')
nr=0
for folder in ('counts','ro-counts','final-counts'):
    root=Path('counters')/folder
    for m in sorted(root.glob('*.manifest')):
        info=parse_manifest(m)
        assert info['workload'] == m.stem and info['args'].startswith('-O0 ')
        assert len(set(info['arm_obj_sha'].values())) == 1
        for line in m.read_text().splitlines():
            if line.startswith('arm\t'):
                _,name,prefix,program,h,obj = line.split('\t')
                target = 'A6' if name == 'A6_dup' else name if name.startswith('A') else name.lower()
                assert prefix == 'no' and h == known[target]

        for t in sorted(root.glob('raw-slots-A-'+info['workload']+'-*.tsv')):
            suffix=t.stem[len("raw-slots-"):]
            meta=root/('run-meta-'+suffix+'.txt')
            assert 'public_manifest_sha256=' + sha(m) in meta.read_text()
            assert 'registry_sha256=' + sha(root/'arms.tsv') in meta.read_text()
            for line in m.read_text().splitlines():
                if line.startswith('arm\t'):
                    _,name,prefix,program,h,obj = line.split('\t')
                    assert f'name={name} prefix={prefix} bin_sha={h} obj_sha={obj}' in meta.read_text()
            ok,errors,slots,events=verify_and_load(info,[t],[meta],suffix.split('-')[2])
            assert ok,errors
            lines=iter((root/('raw-perf-'+suffix+'.jsonl')).read_text().splitlines())
            for slot in slots:
                header=next(lines)
                assert header.startswith('# slot ') and header.endswith(' perf_status=0')
                for k in ('cycle','rot','round','pos','copy','arm'):
                    assert f" {k}={slot[k]} " in header
                for event in events:
                    obj=json.loads(next(lines))
                    assert obj['event']==event and float(obj['counter-value'])==slot['vals'][event]
                    assert obj['pcnt-running']==100 and obj['event-runtime']>0
                nr+=1
            assert next(lines,None) is None
            if 'G1' in suffix:
                for arm in info['arms']:
                    print(folder,info['workload'],arm,*(statistics.median(s['vals'][e] for s in slots if s['arm']==arm) for e in ('instructions:u','ex_ret_brn:u','cycles_total','page-faults')))
print('raw counter slots verified',nr)
assert nr==3584
for k in ('link','live','embed'):
    d=Path('sweeps')/(k+'-report')
    assert (d/'manifest').read_text().splitlines()[0].split()[2:6]==['buster-cc','-O0','buster-cc','-O0']
    z=verify_sweep_dir(d,k,ALL8)
    assert z['init_n']==64 and z['report'] and z['computed_rc']==z['report']['rc']
    bins=digests(Path('build')/'A6.sha256')
    candidates=Path('build')/('embed.sha256' if k=='embed' else 'build.sha256')
    more=digests(candidates)
    for p in PADS:
        bins[f'head/p{p}/buster-cc']=more[f'{k}/p{p}/buster-cc']
    for path,h in bins.items(): assert h+'  '+path in (d/'manifest').read_text()
    print('sweep',k,z['man_id'],z['init_n'],z['ret_n'],z['short_n'],z['worst_cells'],z['worst_val'],z['computed_rc'])
    for c in z['cells']:
        m=c['deciding']
        print('cell',k,c['corpus'],c['pad'],c['first']['ratio'],m['ratio'],m['control'],m['spread'],m['rounds'],m['short_upper'],sep='\t')
for folder,kind in [('sweeps-c','duplicate'),('sweeps-c','dispatch'),('small-final','embed')]:
    sc=Path('small')/folder
    arms = {'duplicate': ('live','live'), 'dispatch': ('base','live'), 'embed': ('base','embed')}[kind]
    for phase in ('preflight','postflight'):
        check = (sc/(phase+'.txt')).read_text()
        assert phase.upper()+'_PASS' in check
        checked = [l.split('\t') for l in check.splitlines() if l.startswith(('base\t','live\t','embed\t','link\t','a4r\t'))]
        assert len({(l[0],l[1]) for l in checked}) == len(checked) == 32
        assert len({tuple(l[4:]) for l in checked}) == 1
        for l in checked:
            assert l[6] == '220' and l[7] == '460808'
            if l[0] != 'a4r':
                assert l[3] == binary(l[0], l[1][1:])
    for w in ('tiny','ctest220'):
        values=[]
        for p in PADS:
            cell=sc/'runs'/kind/w/('p'+p)
            dec=json.loads((cell/'decision.json').read_text())
            assert (dec['arm_a'],dec['arm_b']) == arms and dec['pad']==p and dec['workload']==w
            n=0
            for n,attempt in enumerate(sorted(cell.glob('attempt-*')),1):
                assert n in (1,2)
                if n==2: assert a['exact_over_1pct']
                meta=json.loads((attempt/'meta.json').read_text())
                assert (meta['arm_a'],meta['arm_b']) == arms
                assert (meta['sha_a'],meta['sha_b']) == tuple(binary(arm,p) for arm in arms)
                assert (meta['workload'],meta['pad'],meta['sets'],meta['rounds']) == (w,p,2*n,25)
                assert meta['source_date_epoch'] == '1700000000'
                if w == 'ctest220':
                    copies=json.loads((attempt/'copy-inodes.json').read_text())
                    assert len(copies)==len({r['ino'] for r in copies})==8*n
                    for i,copy in enumerate(copies):
                        side = 'a' if i%4 in (0,3) else 'b'
                        assert copy['unit']==f'u{i:02d}' and copy['sha256']==meta['sha_'+side]
                raw=attempt/'raw.txt'
                assert meta['rc']==0 and meta['raw_sha256']==sha(raw) and meta['status']=='OK'
                a=parse_and_validate_both_orders_raw(raw,want_sets=2*n,want_rounds=25,require_cycles=True)
                assert a['exact_over_1pct']==meta['exact_over_1pct'] and a['geom_wall_ratio']==meta['geom_wall_ratio']
                assert a['faults_delta'] == meta['faults_delta']
                if n==1:
                    assert a['exact_over_1pct']==dec['retested']==dec['first_over_1pct']
                    assert a['geom_wall_ratio']==dec['first_ratio']
            assert n>0 and a['exact_over_1pct']==dec['deciding_over_1pct']
            assert n==1+dec['retested'] and a['geom_wall_ratio']==dec['deciding_ratio']
            faults=a['faults_delta']/(220 if w=='ctest220' else 1)
            values.append((a['geom_wall_ratio'],faults,p))
            print('startup',kind,w,p,n,dec['first_ratio'],a['geom_wall_ratio'],a['wall_ci']['files']['low'],a['wall_ci']['files']['high'],a['wall_ci']['rounds']['ratio'],faults,sep='\t')
        print('startup summary',kind,w,'worst',max(values),'mean ratio and faults/file',statistics.mean(x[0] for x in values),statistics.mean(x[1] for x in values))
