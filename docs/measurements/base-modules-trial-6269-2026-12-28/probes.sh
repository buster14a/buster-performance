#!/bin/bash
# probes.sh BUSTER LLVM: the small probes that README.md describes, in a few seconds.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
W=$(mktemp -d)
for form in 0 1; do
    "$2/bin/clang" -O1 -g1 -march=x86-64 -I"$1/src" -DBUSTER_WF_LIBC_SYSCALLS=$form "$here/probe.c" -o "$W/plain$form"
    "$2/bin/clang" -O1 -g1 -march=x86-64 -I"$1/src" -DBUSTER_WF_LIBC_SYSCALLS=$form -fsanitize=address "$here/probe.c" -o "$W/asan$form"
    "$W/plain$form" errors
    { "$W/asan$form" overflow 2>&1 || true; } | grep -oE "^the .*|AddressSanitizer: [a-z-]*overflow" | sort -u | sed "s/^Address/form $form: Address/"
done
for i in $(seq 20); do "$W/plain0"; done | sort | uniq -c
printf '__attribute__((weak)) _Thread_local long shared[64] = { 1 }; long* NAME(void) { return shared; }\n' > "$W/w.c"
printf 'long* a(void); long* b(void); int main(void) { return a() != b(); }\n' > "$W/m.c"
"$2/bin/clang" -O2 -DNAME=a -c "$W/w.c" -o "$W/a.o" && "$2/bin/clang" -O2 -DNAME=b -c "$W/w.c" -o "$W/b.o"
"$2/bin/clang" -fuse-ld=lld "$W/m.c" "$W/a.o" "$W/b.o" -o "$W/two"
echo "a weak thread-local variable of 512 bytes in two objects: $(size -A "$W/two" | awk '/^\.tdata/ { print $2 }') bytes"
rm -r "$W"
