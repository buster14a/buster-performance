#!/usr/bin/env bash
# List what a cold compile reads: read() sizes by file, getdents, mmaps. Usage: e4_io.sh CORPUS
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CC="$DIR/base/buster-wf-cc-p0"
OUT=/dev/shm/wf_e4io_claude
rm -rf "$OUT"; mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
source "$DIR/scripts/corp.sh"
c="$1"
args_for "$c"
cd "$RUNDIR"
"$CC" "${ARGS[@]}"
strace -y -f -e trace=read,pread64,openat,getdents64,mmap,madvise,write,writev,pwrite64,ftruncate,process_madvise,munmap -o "$OUT/st.txt" "$CC" "${ARGS[@]}"
python3 - "$OUT/st.txt" <<'PY'
import re,sys,collections
rd=collections.Counter(); nread=0; tot=0; sizes=[]
gd=0; gdb=0; mm=[]; mad=[]; opens=0; fails=0; wr=0; wrb=0
dirs=collections.Counter()
for line in open(sys.argv[1]):
    m=re.match(r'\d+\s+read\(\d+<([^>]*)>, .*\) = (\d+)',line)
    if m:
        n=int(m.group(2)); rd[m.group(1)]+=n; nread+=1; tot+=n; continue
    m=re.match(r'\d+\s+getdents64\(\d+<([^>]*)>.*\) = (\d+)',line)
    if m:
        gd+=1; gdb+=int(m.group(2)); dirs[m.group(1)]+=int(m.group(2)); continue
    m=re.match(r'\d+\s+openat\(.*\) = (-?\d+)',line)
    if m:
        opens+=1
        if int(m.group(1))<0: fails+=1
        continue
    m=re.match(r'\d+\s+(mmap|munmap|madvise|process_madvise|ftruncate)\((.*)\) = (.*)',line)
    if m:
        mm.append(line.strip()[:170]); continue
    m=re.match(r'\d+\s+(write|writev|pwrite64)\(.*\) = (\d+)',line)
    if m: wr+=1; wrb+=int(m.group(2))
sz=sorted(rd.values())
print("reads",nread,"bytes",tot,"files",len(rd),"opens",opens,"failed",fails)
if sz:
    import statistics
    print("file bytes: median",statistics.median(sz),"p90",sz[int(len(sz)*0.9)],"max",sz[-1])
    for lim in (4096,16384,65536,262144,1<<20,1<<30):
        s=[x for x in sz if x<=lim]
        print("  files <=",lim,":",len(s),"bytes",sum(s))
    for k,v in rd.most_common(8): print("   big:",v,k[-70:])
print("getdents64 calls",gd,"bytes",gdb)
for k,v in dirs.most_common(8): print("   dir:",v,k[-70:])
print("writes",wr,"bytes",wrb)
print("mmap/madvise lines:",len(mm))
for l in mm[:70]: print("  ",l)
PY
