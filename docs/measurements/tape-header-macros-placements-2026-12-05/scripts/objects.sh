#!/usr/bin/env bash
# objects.sh OUT LIST BUILD...: each build (its placement 0) compiles every unit of LIST with and without -g, with
# BUSTER_TEST_TAPE_BAILS set (a file written only where the unit leaves the tape path), one hold of the lock a build
# and list; then every object is compared with the first build's.
set -uo pipefail
cd ~/buster-fast-bench/4037-claude-nbbocz
export EXCLUSIVE_OWNER=claude-nbbocz EXCLUSIVE_TITLE="more measurements for #4037 and #4038" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4037
W=$PWD; OUT=$W/$1; LIST=$W/$2; shift 2
builds=("$@")
mkdir -p $OUT
for b in "${builds[@]}"; do
  mkdir -p $OUT/$b
  ~/buster-fast-bench/exclusive.sh bash -c '
    i=0
    while IFS=$'"'"'\t'"'"' read -ra a; do
      i=$((i + 1)); n=${#a[@]}
      args=("${a[@]:1:n-3}")
      (cd "${a[0]}" && BUSTER_TEST_TAPE_BAILS='$OUT/$b'/$i.bails timeout 60 '$W/shifts-$b/compiler-0' "${args[@]}" -o '$OUT/$b'/$i.o > /dev/null 2>&1; echo "$i normal exit $?")
      (cd "${a[0]}" && BUSTER_TEST_TAPE_BAILS='$OUT/$b'/$i.g.bails timeout 60 '$W/shifts-$b/compiler-0' "${args[@]}" -g -o '$OUT/$b'/$i.g.o > /dev/null 2>&1; echo "$i debug exit $?")
    done < '$LIST > $OUT/$b.exits
done
first=${builds[0]}
for b in "${builds[@]}"; do
  same=0; differ=0; bails=0; n=0
  for o in $OUT/$first/*.o; do
    f=$(basename $o); n=$((n + 1))
    if cmp -s $o $OUT/$b/$f; then same=$((same + 1)); else differ=$((differ + 1)); echo "$b $f differs"; fi
  done
  bails=$(ls $OUT/$b/*.bails 2>/dev/null | wc -l)
  echo "$b: $n objects, $same identical to $first, $differ differ; $bails left the tape path; exits not 0: $(grep -vc 'exit 0$' $OUT/$b.exits)"
done | tee $OUT/summary.txt
echo done
