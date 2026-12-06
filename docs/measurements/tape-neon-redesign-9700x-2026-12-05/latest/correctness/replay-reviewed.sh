#!/usr/bin/env bash
# Reproduce archived behavior: replay.sh COMPILER_DIR NEW_OUTPUT_DIR [CLANG]
set -euo pipefail
export LC_ALL=C TZ=UTC
unset SOURCE_DATE_EPOCH BUSTER_TAPE BUSTER_NO_DIRECT BUSTER_TEST_TAPE_BAILS
bin=$(realpath -- "${1:?compiler directory containing compiler-base and compiler-neon}")
out=$(realpath -m -- "${2:?new output directory}")
clang=${3:-clang}
cd -- "$(dirname -- "$0")"
mkdir -- "$out"
lock=()
if [[ -x "$HOME/buster-fast-bench/exclusive.sh" ]]; then
    : "${EXCLUSIVE_OWNER:?}" "${EXCLUSIVE_TITLE:?}" "${EXCLUSIVE_LINK:?}"
    lock=("$HOME/buster-fast-bench/exclusive.sh")
fi
printf 'case\tcompiler\tproducer\texpected_C_result\tobserved_exit\tbail\n' > "$out/outcomes.tsv"
for c in idents counter line ctor proto; do
    case $c in
        idents) correct=23; candidate=7 ;;
        counter) correct=1; candidate=0 ;;
        line) correct=94; candidate=1 ;;
        ctor) correct=7; candidate=0 ;;
        proto) correct=17; candidate=17 ;;
    esac
    for role in clang base neon; do
        obj="$out/$c-$role.o"
        exe="$out/$c-$role"
        bail="$exe.bails"
        if [[ $role == clang ]]; then
            "${lock[@]}" "$clang" -O0 -c -isystem sys "$c.c" -o "$obj"
        else
            "${lock[@]}" env BUSTER_TEST_TAPE_BAILS="$bail" "$bin/compiler-$role" --tape -c -isystem sys "$c.c" -o "$obj"
        fi
        "${lock[@]}" "$clang" "$obj" -o "$exe"
        status=0
        "${lock[@]}" "$exe" || status=$?
        producer=$(readelf -p .comment "$obj" | sed -n 's/^.*]  //p')
        why=-
        if [[ -s $bail ]]; then why=$(cut -f1 "$bail"); fi
        printf '%s\t%s\t%s\t%d\t%d\t%s\n' "$c" "$role" "$producer" "$correct" "$status" "$why" >> "$out/outcomes.tsv"
        expected=$correct
        if [[ $role == neon ]]; then expected=$candidate; fi
        [[ $status == "$expected" ]] || { cat "$out/outcomes.tsv"; exit 1; }
        if [[ $role != clang ]]; then
            want='buster tape'
            if [[ $c:$role == ctor:base || $c:$role == proto:neon ]]; then want='buster-fast'; fi
            [[ $producer == "$want" ]] || { cat "$out/outcomes.tsv"; exit 1; }
        fi
    done
done
cat "$out/outcomes.tsv"
