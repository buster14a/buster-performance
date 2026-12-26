set -eu
set -euo pipefail
arms="main2 shared base dispatch"
for n in 1 2 3 4; do
    for p in 0 3 6; do
        cp --reflink=never bin/main2.lua.$p bin/ref$n.lua.$p
        cp --reflink=never bin/shared.lua.$p bin/new$n.lua.$p
        cmp bin/main2.lua.$p bin/ref$n.lua.$p
        cmp bin/shared.lua.$p bin/new$n.lua.$p
        cmp bin/main2.lua.$p bin/base.lua.$p
        cmp bin/shared.lua.$p bin/dispatch.lua.$p
    done
    arms="$arms ref$n new$n"
done
for arm in $arms; do sha256sum bin/$arm.lua.{0,3,6}; done >logs/tables2-hashes
kit/lock tables2 kit/whole tables2 "$arms" "0 3 6" 25 tables
