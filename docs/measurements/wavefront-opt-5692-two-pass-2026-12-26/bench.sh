set -eu
export LC_ALL=C
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head
cat /proc/loadavg
date -Is
uname -sr
grep 'model name' /proc/cpuinfo | head -1
clang --version
perf --version
for pad in 0 512 1024; do
    cp "base-$pad" "control-$pad"
    sha256sum "base-$pad" "$1-$pad" "control-$pad"
done
sha256sum *.wfir
clang -std=c17 -O2 -Wall -Wextra -Werror measure.c -o measure
taskset -c 2 ./measure "$1" "$2"
date -Is
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head
cat /proc/loadavg
