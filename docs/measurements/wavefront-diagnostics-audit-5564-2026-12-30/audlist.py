# audlist.py DIR [cc|opt]: the violations that the driver accepts without a message, with clang's word on them
import glob,collections,sys
D=sys.argv[1]+'/'; W=sys.argv[2] if len(sys.argv)>2 else 'cc'
E='/home/user/buster-performance/docs/measurements/wavefront-semantics-6202-5564-2026-12-26/'
rows=collections.defaultdict(dict); src={}
for f in glob.glob(D+'*.tsv'):
    for l in open(f):
        p=l.rstrip('\n').split('\t')
        if len(p)>10 and p[3]=='constraint': rows[(p[0],p[1],p[2])][p[4]]=(p[5],p[9],p[10])
for f in glob.glob(E+'*.tsv'):
    for l in open(f):
        p=l.rstrip('\n').split('\t')
        if len(p)>=5: src[(p[0],p[1])]=p[4]
n=0
for k,v in sorted(rows.items()):
    if v.get(W,('','',''))[1]=='silent':
        n+=1; c=v['clang']; print(*k,'| clang','ERR' if c[0]!='0' else 'warn',c[2][c[2].find(': ')+1:][:62],'|',src.get(k[:2],'?')[:140])
print(n)
