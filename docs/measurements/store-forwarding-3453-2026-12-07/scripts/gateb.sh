#!/bin/bash
# gateb.sh NAME ROUNDS COMPILER...: benchmark-bind --functions 2000, pinned to CPU 2, with the arenas' pages as an idle
# host's whatever the load at the start (BUSTER_TEST_HOST_BUSY=0), each compiler-COMPILER and its four placements of
# bind_benchmark.c taking turns, ROUNDS rounds; a round a hold of the lock. Into bind/gate-NAME/COMPILER[sSHIFT]-ROUND.log.
# Writes bind/gate-NAME.status.
mkdir -p ~/buster-fast-bench/3453-index-claude-fable/bind
cd ~/buster-fast-bench/3453-index-claude-fable/bind || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='one bind join' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
name=$1; rounds=$2; shift 2
mkdir -p gate-$name; rm -f gate-$name.status
cat > gate-$name.run.sh <<INNER
#!/bin/bash
# gate-$name.run.sh ROUND
round=\$1
for s in "" s64 s448 s1024 s2560; do
    for c in $@; do
        BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-\$c\$s benchmark-bind --functions 2000 > gate-$name/\$c\$s-\$round.log 2>&1
        echo "\$c\$s \$round \$? \$(cat /proc/loadavg)" >> gate-$name.status
    done
done
INNER
chmod +x gate-$name.run.sh
for round in $(seq 1 $rounds); do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 600 ./gate-$name.run.sh $round >> gate-$name.log 2>&1
done
echo done >> gate-$name.status
