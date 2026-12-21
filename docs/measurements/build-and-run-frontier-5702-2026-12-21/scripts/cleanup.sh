#!/usr/bin/env bash
# buster#5702: one hold to record the host's versions and hashes, then remove this census's work files and trees.
# Keeps bin/, dl/, logs/, results/ and scripts/ of ~/buster-fast-bench/5702-claude.
set -u
export EXCLUSIVE_OWNER=claude-5702
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5702
export EXCLUSIVE_TITLE="Build-and-run census: provenance and cleanup (buster#5702)"
exec /home/david/buster-fast-bench/exclusive.sh timeout -k 5 300 bash -c '
echo "== provenance $(date -u +%FT%TZ)"
uname -r
lscpu | grep -E "^Model name|^CPU\(s\)|^Thread"
echo "THP: $(cat /sys/kernel/mm/transparent_hugepage/enabled)"
echo "governor cpu2: $(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null)"
echo "boost: $(cat /sys/devices/system/cpu/cpufreq/boost 2>/dev/null)"
ldd --version | head -1
perf --version
/usr/bin/clang --version | head -1
/usr/bin/opt --version | grep -i "llvm version"
/usr/bin/llc --version | grep -i "llvm version"
/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang --version | head -1
sha256sum /home/david/buster-fast-bench/5702-claude/bin/* /home/david/buster-fast-bench/5702-claude/dl/speedtest1.c
sha256sum /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/shell.c
echo "== sizes"
du -sh /dev/shm/5702-claude /home/david/buster-fast-bench/5702-claude/tape /home/david/buster-fast-bench/5702-claude/main /home/david/buster-fast-bench/5702-claude/inputs/c-testsuite /home/david/buster-fast-bench/5702-claude/inputs/lua /home/david/buster-fast-bench/5702-claude/inputs/raddebugger /home/david/buster-fast-bench/5702-claude/lists
echo "== remove"
rm /home/david/buster-fast-bench/5702-claude/inputs/corpus
rm -rf /dev/shm/5702-claude /home/david/buster-fast-bench/5702-claude/tape /home/david/buster-fast-bench/5702-claude/main /home/david/buster-fast-bench/5702-claude/inputs/c-testsuite /home/david/buster-fast-bench/5702-claude/inputs/lua /home/david/buster-fast-bench/5702-claude/inputs/raddebugger /home/david/buster-fast-bench/5702-claude/lists
rmdir /home/david/buster-fast-bench/5702-claude/inputs
ls -la /home/david/buster-fast-bench/5702-claude
du -sh /home/david/buster-fast-bench/5702-claude
ls -ld /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
df -h /home /dev/shm | tail -2
echo CLEANUP_DONE
'
