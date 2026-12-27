#!/bin/bash
# Untimed. Recheck all real inputs, the boundary matrix and independent C subset.
set -euo pipefail
export LC_ALL=C
here=$(dirname "$(realpath "$0")")
cd "$1"
cc=$(realpath "$2")
cases=16
jobs=${JOBS:-4}
strict=(-std=gnu17 -Werror=conversion -Werror=sign-conversion -Werror=shift-count-overflow
        -Werror=shift-count-negative -Werror=shift-negative-value -Werror=overflow
        -Werror=return-type -ffp-contract=off)
export UBSAN_OPTIONS=exitcode=86:halt_on_error=1:print_stacktrace=0
export ASAN_OPTIONS=detect_leaks=0:exitcode=87:symbolize=0:halt_on_error=1

# Test builds observe failures and fuel. Feed the exact, uninstrumented
# inputs to the same caller with only cases known to finish.
run_c() {
    local u=$1 number=$2 arm=$3 compiler=$4 p=tmp/$1 obj=tmp/$1.$3.$4.o src=all/$1.$3.c
    local expected=$p.normal
    local filter=(normal)
    if [[ $arm == test ]]; then src=$p.test.c; expected=$p.ref; filter=(); fi
    case "$compiler" in
        wf) "$cc" -c "$src" -o "$obj" ;;
        clang) clang -O2 "${strict[@]}" -Werror=integer-overflow -c "$src" -o "$obj" ;;
        gcc) gcc -O2 "${strict[@]}" -c "$src" -o "$obj" ;;
        ub) clang -O1 -fsanitize=undefined -fno-sanitize-recover=all -ffp-contract=off -c "$src" -o "$obj" ;;
    esac
    local link=()
    if [[ $compiler == ub ]]; then link=(-fsanitize=undefined); fi
    clang -no-pie "${link[@]}" "$p.driver.o" "$obj" -o "$obj.run"
    timeout 45 "$obj.run" "$number" "${filter[@]}" < "$p.ref" > "$obj.out"
    cmp "$expected" "$obj.out"
    if [[ $compiler == wf && $arm != test ]]; then ./object "$obj" "all/$u.ids" > "$obj.audit"; fi
}

pair() {
    local u=$1 number=$cases path=all/$1.bbb p=tmp/$1
    if [[ $u == edges || $u == sanity ]]; then
        cp "$u.test.c" "$u.driver.c" tmp/
        if [[ $u == edges ]]; then path=edges.bbb; number=edges; else path=$here/sanity.bbb; number=1; fi
    fi
    ./reference "$path" "$number" > "$p.ref"
    if [[ $u == sanity ]]; then diff -u "$here/sanity.out" "$p.ref"
    elif [[ $u == edges ]]; then test "$(wc -l < "$p.ref")" -eq 112000
    else test "$(wc -l < "$p.ref")" -eq "$(($2*cases))"; fi
    awk '$3==0' "$p.ref" > "$p.normal"
    clang -I"$here" -O0 -c "$p.driver.c" -o "$p.driver.o"
    for compiler in wf clang gcc ub; do
        run_c "$u" "$number" test "$compiler" 2> "$p.test.$compiler.log"
        if [[ $u != edges && $u != sanity && $compiler != ub ]]; then
            for arm in plain checked; do run_c "$u" "$number" "$arm" "$compiler" 2> "$p.$arm.$compiler.log"; done
        fi
    done
    if [[ $u != edges && $u != sanity ]]; then
        clang -march=native -Wno-everything -fsyntax-only "all/$u.orig.c"
        "$cc" -c "all/$u.orig.c" -o "$p.orig.wf.o"
        ./object "$p.orig.wf.o" "all/$u.ids" > "$p.orig.wf.o.audit"
    fi
    echo "pair $u"
}

native() {
    local p=proof/$1
    ./reference "native/$1.bbb" "$cases" "$p.bin" > "$p.ref"
    cat "native/$1.orig.c" "$1.bridge" > "$p.c"
    clang -fno-sanitize-recover=all -fsanitize=address,undefined -O1 -ffp-contract=off -march=native \
        -Wno-everything -Werror=uninitialized -Werror=sometimes-uninitialized -Werror=implicit-function-declaration \
        -Wl,--export-dynamic -o "$p.run" "$here/compare.c" "$p.c" -ldl 2> "$p.log"
    "$p.run" < "$p.bin" > "$p.got" 2> "$p.err"
    test "$(awk '$3==0' "$p.ref" | wc -l)" -eq "$(wc -l < "$p.got")"
    test "$(awk '$3=="ok"{print $1}' "$p.got" | sort -u | wc -l)" -eq "$2"
    echo "native $1"
}

category() {
    for arm in orig plain checked; do
        local p=objects/$1.$2.$arm
        "$cc" -c "$1/$2.$arm.c" -o "$p.o" 2> "$p.log"
        ./object "$p.o" "$1/$2.ids" > "$p.audit"
    done
}

case "${3:-all}" in
    --pair) pair "$4" "$5" ;;
    --native) native "$4" "$5" ;;
    --set) category "$4" "$5" ;;
    all|pair|native|sets)
        mkdir -p proof objects
        make -f "$here/Makefile" check-reference object
        sha256sum --quiet -c inputs.lock
        for sums in *.sha256; do sha256sum --quiet -c "$sums"; done
        if [[ ${3:-all} == all || $3 == pair ]]; then
            { printf 'edges 280\nsanity 10\n'; cat all/list; } |
                xargs -P "$jobs" -n2 bash "$here/verify.sh" "$PWD" "$cc" --pair
        fi
        if [[ ${3:-all} == all || $3 == native ]]; then
            xargs -P "$jobs" -n2 bash "$here/verify.sh" "$PWD" "$cc" --native < native/list
        fi
        if [[ ${3:-all} == all || $3 == sets ]]; then
            while read -r set rest; do
                if [[ $set != all && $set != set ]]; then awk -v s="$set" '{print s,$1}' "$set/list"; fi
            done < translation.tsv | xargs -P "$jobs" -n2 bash "$here/verify.sh" "$PWD" "$cc" --set
        fi
        ;;
    *) exit 2 ;;
esac
