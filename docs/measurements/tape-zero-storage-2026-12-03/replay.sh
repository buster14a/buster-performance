#!/usr/bin/env bash
set -euo pipefail
: "${BASE:?Path to the base compiler}"
: "${HEAD_COMPILER:?Path to the candidate compiler}"
: "${BUSTER_FROZEN_CORPUS:?Path to the frozen preprocessor-391e729af658 corpus}"
: "${CLANG:?Path to Clang 23.1.4}"
root=$(cd "$(dirname "$0")" && pwd)
out=${OUTPUT_DIR:-"$PWD/zero-storage-objects"}
mkdir -p "$out"
cd "$out"
export BUSTER_FROZEN_CORPUS
gcc -std=c17 -O2 -Wall -Wextra -Werror "$root/inspect.c" -o inspect
for side in base head; do
    bin=$BASE; test "$side" = base || bin=$HEAD_COMPILER
    for name in zero last middle tentative pthread sqlite; do
        bash "$root/workload.sh" "$bin" "$name" "$PWD/$name-$side.o"
        readelf -p .comment "$name-$side.o" | grep -q 'buster tape'
        case $name in zero) n=0;; last) n=1;; tentative) n=2;; middle) n=3;; *) continue;; esac
        "$CLANG" -O2 -DSTYLE="$n" -no-pie "$root/workspace-driver.c" "$name-$side.o" -o "verify-$name-$side"
        "./verify-$name-$side" > "$name-$side.output"
    done
    flags=(--lanes 1 --predefines "$BUSTER_FROZEN_CORPUS/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 --tape -c)
    for cfg in plain pic debug; do
        opts=(); case $cfg in pic) opts=(-fPIC);; debug) opts=(-g);; esac
        "$bin" "${flags[@]}" "${opts[@]}" "$root/shapes.c" -o "shapes-$side-$cfg.o"
        readelf -p .comment "shapes-$side-$cfg.o" | grep -q 'buster tape'
        "$CLANG" -O2 -no-pie "$root/shapes-driver.c" "shapes-$side-$cfg.o" -o "shapes-$side-$cfg"
        "./shapes-$side-$cfg" > "shapes-$side-$cfg.output"
    done
    "$bin" "${flags[@]}" "$root/budget.c" -o "budget-$side.o"
    readelf -p .comment "budget-$side.o" | grep -q 'buster tape'
    "$CLANG" -O2 -no-pie -x c - -x none "budget-$side.o" -o "budget-$side" <<'SRC'
extern int check_budget(void); int main(void) { return check_budget(); }
SRC
    "./budget-$side"
done
sha256sum -c "$root/expected.sha256"
for name in zero last middle tentative; do cmp "$name-base.output" "$name-head.output"; done
for name in last middle tentative; do cmp "$name-base.o" "$name-head.o"; done
"$CLANG" -std=gnu17 -O2 -no-pie -Wno-tautological-compare "$root/shapes-driver.c" "$root/shapes.c" -o shapes-reference
./shapes-reference > reference.output
for cfg in plain pic debug; do for side in base head; do cmp reference.output "shapes-$side-$cfg.output"; done; done
for name in pthread sqlite zero last middle tentative budget; do echo "$name"; ./inspect "$name-base.o" "$name-head.o"; done > comparison.txt
for cfg in plain pic debug; do echo "$cfg"; ./inspect "shapes-base-$cfg.o" "shapes-head-$cfg.o"; done >> comparison.txt
cmp "$root/comparison.txt" comparison.txt
if test -n "${MUSL_SDK:-}"; then
    lib="$MUSL_SDK/usr/lib/x86_64-linux-musl"
    "$CLANG" -std=c17 -D_POSIX_C_SOURCE=200809L -O2 -Wall -Werror -nostdinc -isystem "$MUSL_SDK/usr/include/x86_64-linux-musl" -isystem "$("$CLANG" -print-resource-dir)/include" -c "$root/keys.c" -o keys.o
    for side in base head; do
        ld -static -o "keys-$side" "$lib/crt1.o" "$lib/crti.o" keys.o "pthread-$side.o" --start-group "$lib/libc.a" "$(gcc -print-libgcc-file-name)" --end-group "$lib/crtn.o"
        "./keys-$side" > "keys-$side.output"
    done
    cmp keys-base.output keys-head.output
fi
if test -n "${GDB:-}"; then
    for side in base head; do
        "$GDB" -nx -q -batch -x "$root/debug.gdb" "shapes-$side-debug" > "debug-$side.log" 2>&1
        grep -E '^\$[0-9]+ = ' "debug-$side.log" > "$side.values"
        "$(dirname "$CLANG")/llvm-dwarfdump" --verify "shapes-$side-debug.o"
    done
    cmp base.values head.values
fi
