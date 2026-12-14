#!/bin/bash
# #3479's close-out: where speedtest1's vectorized build runs its extra instructions at znver5. One locked run records
# user instructions (a sample every 20,011) of placement 0's vec and novec builds, then reports them by symbol.
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3479-k3o EXCLUSIVE_TITLE="GitHub issue #3479: close-out (speedtest1 profile)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3479
mkdir -p profile
cat > profile-round.sh <<'INNER'
#!/bin/bash
set -eu
for side in vec novec; do
  rm -rf db; mkdir db
  perf record -q -e instructions:u -c 20011 -o profile/$side.data taskset -c 2 ./bin/st-$side-0 --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 db/t.db > /dev/null 2>&1
done
INNER
chmod +x profile-round.sh
"$HOME/buster-fast-bench/exclusive.sh" timeout 300 ./profile-round.sh
for side in vec novec; do
  perf report -i profile/$side.data --stdio --sort symbol -F overhead,sample,symbol --percent-limit 0 2> /dev/null > profile/$side.txt
done
echo done > profile/DONE
