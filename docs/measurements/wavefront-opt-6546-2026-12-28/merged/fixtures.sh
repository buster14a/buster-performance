# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Run from the repository root in Bash. Usage is described in METHOD.md.
# The production driver and binary reader both use this exact set of files.
# Arguments are the input root, driver, new output directory, mode and level,
# then any additional options for that driver.
set -eu
export LC_ALL=C
inputs=$1
driver=$2
out=$3
mode=$4
level=$5
shift 5
mkdir "$out"
: > "$out/rejected"
sys=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
dates=('-D__TIME__="12:34:56"' '-D__DATE__="Dec 24 2026"')
for f in "$PWD"/src/samples/compiler/{values,objcheck}/*.c "$inputs/lua/src/luac.c"; do
    test -s "$f"
    obj="${f##*/}"
    name="${obj%.c}"
    parent="${f%/*}"
    group="${parent##*/}"
    opt=()
    case "$name" in
        *_main|unity_a|unity_b|unity_c|limits_held_body) continue ;;
        asm_ident) group=values_c17; opt=(-std=c17) ;;
        luac) group=luac; opt=(-DLUA_USE_LINUX) ;;
    esac
    if [ "$group" = objcheck ]; then group=shapes; fi
    base="$out/$group-$name"
    case "$mode" in
        ir) call=("$driver" --file "$f" --dump-bin "$base.ir"); target="$base.ir" ;;
        obj) call=("$driver" -w -c "-O$level" "$f" -o "$base.o"); target="$base.o" ;;
        *) exit 2 ;;
    esac
    test ! -e "$target"
    if ! "${call[@]}" "${sys[@]}" "${dates[@]}" "${opt[@]}" "$@" > "$base.log" 2>&1 || [ ! -s "$target" ]; then
        echo "$group-$name" >> "$out/rejected"
    fi
done
cd "$out"
extension=ir
if [ "$mode" = obj ]; then extension=o; fi
sha256sum *."$extension" > manifest
test "$(( $(wc -l <rejected) + $(wc -l <manifest) ))" = 273
