#!/usr/bin/env bash
# census.sh OUT LIST...: the census build (both PRs and census.patch) compiles every unit of each LIST once,
# appending its #define counts (BUSTER_LAZY_CENSUS) to OUT/LIST-NAME.txt, one hold of the lock a list.
set -uo pipefail
cd ~/buster-fast-bench/4037-claude-nbbocz
export EXCLUSIVE_OWNER=claude-nbbocz EXCLUSIVE_TITLE="more measurements for #4037 and #4038" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4037
W=$PWD; OUT=$W/$1; shift
mkdir -p $OUT
cp $W/census/build/compiler $OUT/compiler-census
for LIST in "$@"; do
  name=$(basename $LIST .txt)
  ~/buster-fast-bench/exclusive.sh bash -c '
    while IFS=$'"'"'\t'"'"' read -ra a; do
      n=${#a[@]}
      args=("${a[@]:1:n-3}")
      echo "unit ${a[n-3]}" >> '$OUT/$name'.txt
      (cd "${a[0]}" && BUSTER_LAZY_CENSUS='$OUT/$name'.txt timeout 60 '$OUT/compiler-census' "${args[@]}" -o /dev/shm/c4037-census.o > /dev/null 2>&1; echo "exit $?" >> '$OUT/$name'.txt)
    done < '$W/$LIST
done
rm -f /dev/shm/c4037-census.o
echo done
