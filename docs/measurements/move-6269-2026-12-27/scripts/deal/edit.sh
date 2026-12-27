#!/bin/bash
# edit.sh TREE NAME: builds TREE's Develop, makes the edits of the build times, and prints what each one's build waits for
export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH; cd $1 || exit 1; L=build/cmake/native/.ninja_log
[ -e src/buster/linker/import.c ] && { A=src/buster/lane.c; I=src/buster/linker/import.c; } || { A=src/buster/compiler/lane.c; I=src/buster/compiler/import.c; }
./build.sh > /dev/null 2>&1 || { echo "$2: build failed"; exit 1; }
one() { # NAME FILE SED
  cp $2 /tmp/claude-0/s/807251852245/scratchpad/deal/keep.$$; sed -i "$3" $2; cmp -s $2 /tmp/claude-0/s/807251852245/scratchpad/deal/keep.$$ && echo "no edit"; n=$(wc -l < $L); s=$(date +%s%N); ./build.sh > /dev/null 2>&1 || echo "failed"; e=$(date +%s%N)
  tail -n +$((n + 1)) $L | python3 -I -c '
import sys,re,collections
u=collections.defaultdict(lambda: collections.defaultdict(int)); seen=set(); other=collections.Counter()
for l in sys.stdin:
    f=l.rstrip("\n").split("\t")
    if len(f)<4 or f[3] in seen: continue
    seen.add(f[3]); t=int(f[1])-int(f[0]); m=re.search(r"Develop/parts/(\w+)/(.*)$",f[3]) or re.search(r"codegen/(\w+)/(.*)$",f[3])
    if m: u[m[1]][m[2]]=t
    else: other[f[3].split("/")[-1]]=t
crit=0; out=[]
for k,v in u.items():
    p={a:b for a,b in v.items() if re.match(r"part\d+\.o$",a)}
    b=other.get(k+".c.o",0); s=max([t for a,t in v.items() if "split" in a or a.endswith(".bc")]+[0]); j=v.get("native.o",0); w=b+s+(max(p.values()) if p else 0)+j
    crit=max(crit,w); out.append("%s: bitcode %d split %d parts %s join %d = %d"%(k.replace("main_unit_",""),b,s," ".join("%s:%d"%(a[4:-2],t) for a,t in sorted(p.items())),j,w))
print("   critical %d ms (without the link)"%crit); print("   "+"\n   ".join(sorted(out)))'
  echo "   wall here $(((e - s) / 1000000)) ms"; cp /tmp/claude-0/s/807251852245/scratchpad/deal/keep.$$ $2; }
echo "== $2: arena"; one arena $A 's/^static BUSTER_MAYBE_UNUSED void arena_release(Arena\* arena);$/&\nvoid arena_build_edit(Arena* arena);/'
echo "== $2: import"; ./build.sh > /dev/null 2>&1; one import $I 's/ && header->sh_size % entry_size == 0;/ \&\& header->sh_size % entry_size == 0 \&\& header->sh_size != 77;/'
./build.sh > /dev/null 2>&1; rm -f /tmp/claude-0/s/807251852245/scratchpad/deal/keep.$$
