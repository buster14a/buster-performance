#!/bin/bash
D=~/buster-fast-bench/3743-opencode-gbs
cd $D; mkdir -p results
export EXCLUSIVE_OWNER=opencode-fable-3743-research EXCLUSIVE_TITLE="one-thread GB/s research on main 86ddcaf3b" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
X=~/buster-fast-bench/exclusive.sh
O=/dev/shm/opencode-gbs/o; t=$'\t'
# every musl unit of a distinct name in one process on one lane: runset2 takes 127 words a line, so through a script
tr '\t' '\n' < lists/musl1.list | tail -n +2 > lists/musl1.args
cat > musl1.sh <<EOS
#!/bin/bash
mapfile -t a < $D/lists/musl1.args
exec $D/buster/build/compiler "\${a[@]}"
EOS
chmod +x musl1.sh
rm -rf $O/musl1; mkdir -p $O/musl1
echo "$O/musl1${t}--lanes${t}1" > lists/musl1x.list
COMPILER=$D/musl1.sh $X ./stat.sh musl1x 5 bails > results/stat-musl1x.txt 2>&1
echo "objects $(ls $O/musl1 | wc -l) of $(grep -c '\.c$' lists/musl1.args); tape's: $(for f in $O/musl1/*.o; do readelf -p .comment $f 2>/dev/null | grep -c 'buster tape'; done | awk '{s += $1} END {print s}')" >> results/stat-musl1x.txt
$X python3 - > results/ladder-tokens.txt 2>&1 <<'PY'
import re, glob, os
tok = re.compile(rb'''[A-Za-z_$][A-Za-z_0-9$]*|\.?[0-9](?:[eEpP][+-]|[A-Za-z_0-9.])*|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'|<<=|>>=|\.\.\.|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|##|[^\s]''')
for f in sorted(glob.glob('/dev/shm/opencode-gbs/ladder/*.c')):
    name = os.path.basename(f)
    if name in ('comments.c', 'skipped.c', 'pre.c'): continue
    print(name, os.path.getsize(f), len(tok.findall(open(f, 'rb').read())))
PY
echo Q5-DONE > results/q5.done
