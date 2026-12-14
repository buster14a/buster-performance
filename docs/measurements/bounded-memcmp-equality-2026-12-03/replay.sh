#!/usr/bin/env bash
set -euo pipefail
src=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${OUTPUT_DIR:?set OUTPUT_DIR}"
cd "$OUTPUT_DIR"
: "${BASE:?set BASE}" "${HEAD_COMPILER:?set HEAD_COMPILER}" "${CLANG:?set CLANG}"
git -C "${BUSTER_REPO:?set BUSTER_REPO}" ls-tree -r --full-tree a86d7d8aaef9a7c14763f084865cd48491c21cd7 |
    awk '$2=="blob" {print $3}' | LC_ALL=C sort -u > oid-list.txt
head -4096 oid-list.txt | python3 -c 'import sys; sys.stdout.buffer.write(bytes.fromhex(sys.stdin.read()))' > oids.bin
echo '4ae835248960b63eca956db5b43e67f422f34afd9d2571787beae0b90481b8ec  oids.bin' | sha256sum -c -
export GIT_OBJECT_IDS="$PWD/oids.bin"
"$CLANG" -O2 "$src/generate.c" -o generate
./generate > generated.c
"$CLANG" -O2 -c "$src/oracle.c" -o oracle.o
for side in base head; do
    bin=$BASE; [[ $side != head ]] || bin=$HEAD_COMPILER
    for mode in tier0 tier1; do
        for config in plain debug; do
            flags=(); [[ $config != debug ]] || flags=(-g)
            bash "$src/compile.sh" "$bin" "$mode" generated.c "generated-$side-$mode-$config.o" "${flags[@]}"
            "$CLANG" -no-pie oracle.o "generated-$side-$mode-$config.o" -o oracle
            ./oracle
        done
        for opt in renamed disabled freestanding; do
            names=()
            case $opt in renamed) flags=(-DRENAMED); names=(-DRENAMED);; disabled) flags=(-fno-builtin-memcmp);; freestanding) flags=(-ffreestanding);; esac
            bash "$src/compile.sh" "$bin" "$mode" "$src/routed.c" "routed-$side-$mode-$opt.o" "${flags[@]}"
            "$CLANG" -O2 -fno-builtin -no-pie "${names[@]}" "$src/routed-driver.c" "routed-$side-$mode-$opt.o" -o routed
            ./routed
        done
    done
done
bash "$src/compare.sh"
mkdir -p normalized
for object in {git,first,order,git-tier0,cpu,cpu-first,sqlite}-{base,head}.o; do
    objcopy --strip-debug "$object" "normalized/$object"
done
sha256sum -c "$src/objects.sha256"
