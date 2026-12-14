#!/bin/bash
# callers.sh SYMBOL COMPILER...: who calls SYMBOL in one link of the small input on the default path, by gdb.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
symbol=$1; shift
for c in "$@"; do
    cat > callers.gdb <<GDB
set pagination off
set confirm off
set startup-with-shell off
break $symbol
commands
silent
bt 3
continue
end
run link-foreign --lanes 1 $(cat inputs/small.args)
quit
GDB
    echo "== $c"
    timeout 200 gdb -q -batch -x callers.gdb ./compiler-$c 2>/dev/null | grep -E "^#[12] " | sed -E 's/^(#[0-9]+) +0x[0-9a-f]+ in /\1 /; s/ \(.*\) at / at /' | awk '$1=="#1"{a=$2" "$4} $1=="#2"{print a" < "$2" "$4}' | sort | uniq -c | sort -rn | head -14
done
