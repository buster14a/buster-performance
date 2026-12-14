#!/bin/bash
# stop.sh: stop verify.sh and its test-tape run (the planted build failed, so it would test the fix's binary).
W=$HOME/buster-fast-bench/3820-claude-ignattr
for p in $(pgrep -f 'verify[.]sh|testtape[.]sh|guard[.]sh'); do echo "kill $p $(tr '\0' ' ' < /proc/$p/cmdline)"; kill $p; done
for p in $(pgrep -f 'exclusive[.]sh'); do
    if [ "$(readlink /proc/$p/cwd)" = "$W/work" ]; then echo "kill $p $(tr '\0' ' ' < /proc/$p/cmdline)"; kill $p; fi
done
for p in $(pgrep -f 'compiler test-tape'); do
    if [ "$(readlink /proc/$p/cwd)" = "$W/work" ]; then echo "kill $p $(tr '\0' ' ' < /proc/$p/cmdline)"; kill $p; fi
done
