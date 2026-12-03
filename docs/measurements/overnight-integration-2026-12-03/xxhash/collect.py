from pathlib import Path
import csv, gzip, hashlib, io, json, re, statistics, subprocess, sys
root=Path(sys.argv[1]); out=Path(sys.argv[2])
base="a86d7d8aaef9a7c14763f084865cd48491c21cd7"
def compressed(name, data):
    (out/name).write_bytes(gzip.compress("".join(data).encode(),mtime=0))
artifacts=[];raw=[];states=[];rows=[]; objects=[]
for group,labels in [("hash",["main","shuffles","addresses","pair","all","main-copy"]),("record",["main","returns","records","pair","all","main-copy"]),("refined",["main","original","refined","original-all","refined-all","main-copy"])]:
    d=root/f"{group}-parts"
    archives=(d/'executables.sha256').read_text().splitlines()
    assert len(archives)==6
    for title,sha in zip(labels,archives):
        digest,name=sha.split()
        artifacts.append((group,title,name,digest))
    assert archives[0].split()[0]==archives[-1].split()[0]
    for work in ["long","short"]:
        target=d/'records'/work
        assert (target/'complete').is_file() and len(list(target.glob('*.ok')))==78
        observations={s:[] for s in labels}
        for i in range(-1,12):
            for slot,offset in enumerate([0,1,5,2,4,3]):
                label=labels[(max(i,0)+offset)%6]; rnd='warm' if i<0 else str(i)
                stem=f'{rnd}-{slot}-{label}'
                assert (target/(stem+'.ok')).is_file()
                result=(target/(stem+'.result')).read_text()
                perf=(target/(stem+'.perf')).read_text()
                expected=(root/('hash-long-expected.output')).read_text().strip() if work=='long' else '65536 short hashes verified, checksum=75e7d5418f2ee2b0'
                assert result.splitlines()[0]==expected
                ns=int(re.search(r'^wall_ns=(\d+)',result,re.M)[1])
                cycles,instructions=[int(re.search(r'(\d+)\s+'+key,perf)[1]) for key in ['cycles:u','instructions:u']]
                rows.append((group,work,rnd,slot,label,ns,cycles,instructions,expected))
                if i>=0: observations[label].append((ns,cycles,instructions))
                raw.append(f'## {group} {work} {stem}\n'+perf+result)
                states.append(f'## {group} {work} {stem}\n'+(target/(stem+'.state')).read_text())
        for label,values in observations.items():
            m=[statistics.median(v) for v in zip(*values)]; print(f'| {group} | {work} | {label} | {m[0]/1e6:.3f} | {m[1]:,.0f} | {m[2]:,.0f} |')
    for obj in sorted(d.glob('*.o')):
        assert 'passes 49948 tests' in (d/(obj.stem+'.sanity.log')).read_text()
        text=subprocess.check_output(['objcopy','--dump-section','.text=/dev/stdout',str(obj),'/dev/null'])
        objects.append((group,obj.stem,obj.stat().st_size,len(text),hashlib.sha256(obj.read_bytes()).hexdigest(),hashlib.sha256(text).hexdigest()))
def write(name,headers,values):
    with (out/name).open('w',newline='') as out_file:
        w=csv.writer(out_file,delimiter='\t',lineterminator='\n'); w.writerow(headers.split()); w.writerows(values)
write('samples.tsv','series workload round slot variant wall_ns cycles_u instructions_u verified',rows)
write('artifacts.tsv','series variant filename sha256',artifacts)
write('objects.tsv','series compiler_revision file_bytes text_bytes object_sha256 text_sha256',objects)
compressed('raw-perf.txt.gz',raw);compressed('host-load.txt.gz',states)
