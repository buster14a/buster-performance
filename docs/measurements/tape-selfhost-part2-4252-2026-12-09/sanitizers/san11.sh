#!/bin/bash
# san11.sh: ASan and MSan builds at build/wt-head's checkout (402a7c6a5), each running test-tape and test-tape-stream
# from the worktree's root.
cd /home/user/buster/build/wt-head || exit 1
echo "head $(git rev-parse --short HEAD) dirty $(git status --short | wc -l)"
for s in address memory; do
    if BUSTER_SANITIZER=$s ./build.sh --config Release --jobs 3 > /home/user/buster/build/g2-4252/san-$s-build.log 2>&1; then
        bin=$(./build.sh print-output --config Release 2>/dev/null | tail -1)
        [ -x "$bin" ] || bin=build/compiler
        echo "$s build ok: $bin"
        for t in test-tape test-tape-stream; do
            BUSTER_SANITIZER=$s timeout 3000 "$bin" $t > /home/user/buster/build/g2-4252/san-$s-$t.log 2>&1
            echo "$s $t exit $? $(grep -ciE 'ERROR: (Address|Memory)Sanitizer|runtime error' /home/user/buster/build/g2-4252/san-$s-$t.log) sanitizer reports"
        done
    else
        echo "$s build FAILED"; tail -5 /home/user/buster/build/g2-4252/san-$s-build.log
    fi
done
echo done
