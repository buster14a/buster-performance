#!/bin/bash
# #4250's -Werror slice again, at its final head: 'werror' rebuilt there (Release, under the lock); musl's lists cut to the
# units whose -Wall -Werror -c the full pipeline compiles (an error stops abrun's round: -Werror makes -Wall's warnings
# errors), found in one untimed run under the lock; G1 of the four corpora and G2 (plain -c of sqlite3.c, head against
# werror, five rounds) as in werror.sh.
set -u
D=$HOME/buster-fast-bench/4250-claude
export EXCLUSIVE_OWNER=4250-claude EXCLUSIVE_TITLE="buster#4250: tape -Werror slice G1/G2 (final head)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4250
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd $D
git -C werror fetch -q origin claude/tape-werror-4250 && git -C werror checkout -q 26407f453abf861f818b936e7758919c02133adb && echo "werror at $(git -C werror rev-parse HEAD)"
(cd werror && $X ./build.sh --config Release > $D/results/build-werror2.log 2>&1; echo "build werror $?")
cat > $D/filter.sh <<'F'
#!/bin/bash
# The lines of list $2 whose compile by $1 exits 0, their numbers on stdout.
n=0
while IFS= read -r line; do
  n=$((n+1))
  IFS=$'\t' read -r -a f <<< "$line"
  (cd "${f[0]}" && "$1" "${f[@]:1}" > /dev/null 2>&1) && echo $n
done < "$2"
F
chmod +x $D/filter.sh
$X bash -c "$D/filter.sh $D/werror/build/compiler $D/lists/musl.EB > $D/lists/musl.ok"
echo "musl ok $(wc -l < $D/lists/musl.ok)"
for s in A B; do awk 'NR==FNR { keep[$1]; next } FNR in keep' $D/lists/musl.ok $D/lists/musl.E$s > $D/lists/muslok.E$s; done
cd $D/work
for c in empty sqlite lua muslok; do
  case $c in muslok) r=5 ;; *) r=11 ;; esac
  $X bash -c "taskset -c 2 $D/abrun $D/werror/build/compiler $r $D/lists/$c.EA $D/lists/$c.EB; echo exit \$?" > $D/results/werror2-g1-$c.txt 2>&1
  echo "g1 $c $?"
done
for round in 1 2 3 4 5; do
  for tree in head werror; do
    $X taskset -c 2 $D/$tree/build/compiler measure-compile --runs 3 -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
      -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o $D/work/g2-$tree.o > $D/results/werror2-g2-$tree-$round.txt 2>&1
    echo "g2 $tree $round $?"
  done
done
rm -f $D/work/*.o
echo werror2-done
