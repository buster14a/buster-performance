#!/bin/bash
# run.sh BUSTER WORK [FAULT...]: the experiment, from a checkout of buster that has df17369f6. Without faults it builds the prototype, runs its nine
# functions and prints what `show.txt` holds. With names from fault.py (or `all`), it plants each and prints one line for it.
here=$(cd "$(dirname "$0")" && pwd); buster=$1; work=$2; shift 2; mkdir -p "$work"; cd "$work" || exit 1
flags=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
build() # NAME [FAULT]
{
    rm -rf "tree_$1"; mkdir "tree_$1"; git -C "$buster" archive df17369f6 src/buster | tar -xm -C "tree_$1"
    python3 "$here/proto_patch.py" "tree_$1" > /dev/null && { [ -z "$2" ] || python3 "$here/fault.py" "tree_$1" "$2"; } || return 1
    clang "${flags[@]}" -std=c17 -O1 -fno-strict-aliasing "-Itree_$1/src" -w "$here/harness.c" -o "h_$1" -lm
}
one()
{
    build "$1" "$1" || { echo "$1 | build failed"; return; }
    timeout 60 "./h_$1" "$1.s" > "$1.txt" 2> /dev/null; n=-
    clang -O1 -march=x86-64-v4 -w "$here/driver.c" "$1.s" -o "d_$1" 2> /dev/null && n=$(timeout 60 "./d_$1" 2> /dev/null | grep -c WRONG)
    echo "$1 | checker refuses $(grep -c REFUSES "$1.txt") of 9: $(grep -m1 REFUSES "$1.txt" | sed 's/.*REFUSES: //; s/; rows.*//') | natively wrong: $n"
    rm -rf "tree_$1" "d_$1" "h_$1"
}
if [ $# = 0 ]; then
    build base && ./h_base out.s && clang -O1 -march=x86-64-v4 -w "$here/driver.c" out.s -o driver && ./driver
else
    [ "$1" = all ] && set -- $(sed -n "s/^ '\([a-z0-9-]*\)':.*/\1/p" "$here/fault.py")
    export -f build one; export here buster; for f; do echo "$f"; done | xargs -P 4 -I{} bash -c "$(declare -p flags); one {}"
fi
