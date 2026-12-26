set -eu
set -euo pipefail
arms=""
for n in 1 2 3 4 5 6 7 8; do
    for p in 0 3 6; do
        cp --reflink=never bin/main2.lua.$p bin/oldc$n.lua.$p
        cp --reflink=never bin/shared.lua.$p bin/modc$n.lua.$p
        cmp bin/main2.lua.$p bin/oldc$n.lua.$p
        cmp bin/shared.lua.$p bin/modc$n.lua.$p
    done
    if ((n % 2)); then arms="$arms oldc$n modc$n"; else arms="$arms modc$n oldc$n"; fi
done
for arm in $arms; do sha256sum bin/$arm.lua.{0,3,6}; done >logs/tables3-hashes
kit/lock tables3 kit/whole tables3 "$arms" "0 3 6" 25 tables
