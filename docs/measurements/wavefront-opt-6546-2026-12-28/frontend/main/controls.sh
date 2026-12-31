#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Transfer the review cases to the implementation that reached main.
set -euo pipefail
export LC_ALL=C
if [[ $# != 3 ]]; then
    echo "usage: bash controls.sh MAIN_SOURCE PROTOTYPE_SOURCE NEW_DIRECTORY" >&2
    exit 2
fi
root=$(realpath -e -- "$1")
proto=$(realpath -e -- "$2")
q=$(cd "$(dirname "$0")" && pwd -P)
r=$(cd "$q/../.." && pwd -P)
mkdir -- "$3"
cd -- "$3"
b="$root/buster-opt"
sys=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
values="$root/src/samples/compiler/values"
# Use the same input factory as the prototype gate, including both redeclaration orders.
src="$proto/src/tests/compiler/gates_objcheck.c"
{
    head -2 "$src"
    printf '%s\n' '#include <stdbool.h>' '#include <stdint.h>' '#include <stdio.h>'
    sed -n '/^static bool wf_oc_declaration_unit(/,/^}/p' "$src"
    printf 'int main(void)\n{\n'
    sed -n '/^static bool wf_oc_declaration_control(/,/^    char\* av\[units/{ /static const uint32_t depths\[\]/,/^    char\* av\[units/{ /char\* av\[units/!p; } }' "$src"
    cat <<'END'
    for (uint32_t i = 0; i < units; ++i)
    {
        char path[80];
        snprintf(path, sizeof(path), "decl%02u.c", i);
        if (i < redeclaration)
        {
            if (!wf_oc_declaration_unit(path, i, i < prototypes ? 0u : depths[i - prototypes])) return 1;
        }
        else
        {
            FILE* f = fopen(path, "w");
            if (!f || fputs(redeclarations[i - redeclaration], f) < 0 || fclose(f)) return 1;
        }
    }
    return units != 21;
}
END
} > make-cases.c
clang -std=c17 -O2 -Wall -Wextra -Werror make-cases.c -o make-cases
./make-cases
for tile in 0 64; do
    for full in default full; do
        options=()
        if [[ $full == full ]]; then options=(--no-demand); fi
        dir=types-$tile-$full
        mkdir "$dir"
        (cd "$dir"; "$b" -O2 -w -c --opt-verify --tile-target "$tile" "${options[@]}" ../decl*.c
         sha256sum decl*.o) > "$dir.sha256"
        test "$(wc -l < "$dir.sha256")" == 21
        cmp types-0-default.sha256 "$dir.sha256"
    done
done
echo 'PASS 12 held prototypes, 6 volatile chains, 3 redeclarations, two tile sizes, two header modes'
clang -std=c17 -O2 -Wall -Wextra -Werror "$r/versions.c" -o versions
printf 'fixture\tlevel\ttile\tobject_sha256\trun_stdout_sha256\n' > cases.tsv
run_one() {
    local name=$1 file=$2 caller=$3
    local level tile tag
    local -a call=()
    if [[ -n $caller ]]; then
        clang -std=gnu17 -O0 -w -c "$caller" -o "$name-caller.o"
        call=("$name-caller.o")
    fi
    clang -std=gnu17 -O0 -w -c "$file" -o "$name-ref.o"
    clang -no-pie "$name-ref.o" "${call[@]}" -lm -o "$name-ref"
    "./$name-ref" > "$name-ref.txt"
    for level in 1 2; do
        for tile in 0 64; do
            tag="$name-$level-$tile"
            "$b" -std=gnu17 -w -c -O"$level" -o "$tag.o" --opt-verify --tile-target "$tile" \
                "${sys[@]}" "$file" > "$tag.log" 2>&1 || { tail -12 "$tag.log"; exit 1; }
            clang -no-pie "$tag.o" "${call[@]}" -lm -o "$tag"
            "./$tag" > "$tag.txt"
            cmp "$name-ref.txt" "$tag.txt"
            printf '%s\t%d\t%d\t%s\t%s\n' "$name" "$level" "$tile" \
                "$(sha256sum "$tag.o" | cut -c1-64)" "$(sha256sum "$tag.txt" | cut -c1-64)" >> cases.tsv
        done
    done
    echo "PASS $name, O1 and O2, default and 64-token tiles"
}
for file in "$r"/controls/*.c; do
    name=$(basename "$file" .c)
    run_one "$name" "$file" ""
done
for order in apart together; do
    ./versions 4096 "$order" > "$order.c"
    run_one "$order" "$order.c" ""
done
for name in attr_front vla_types type_quals const_values declared_scope hidden_scopes always_inline_scope; do
    run_one "$name" "$values/$name.c" "$values/${name}_main.c"
done
test "$(wc -l < cases.tsv)" == 61
# Count the actual member accesses in the same small leaf functions as the historical check.
printf 'level\tcomplete\talias\ttile\ttop\tnested\tlink\tplain\treads\twrites\tobject\n' > members.tsv
for level in 1 2; do
 for complete in 0 1; do
  for alias in default off; do
   opts=()
   if [[ $alias == off ]]; then opts=(-fno-strict-aliasing); fi
   for tile in 0 64; do
    tag="members-$level-$complete-$alias-$tile"
    "$b" -w -O"$level" -DCOMPLETE="$complete" --opt-verify --opt-strict --tile-target "$tile" "${opts[@]}" \
        -c "$r/members/unused.c" -o "$tag.o"
    objdump --no-show-raw-insn -dr "$tag.o" > "$tag.s"
    printf '%d\t%d\t%s\t%d' "$level" "$complete" "$alias" "$tile" >> members.tsv
    awk '/^[0-9a-f]+ <.*>:$/ {fn=$2;sub("^<","",fn);sub(">:$","",fn);n[fn]=0;nf++}
         /\(%rdi\)/ {if($2~/^lea/)exit 1;n[fn]++}
         END{m=split("drop_top drop_nested drop_link drop_plain read_pair write_pair",a)
         if(nf!=m)exit 1
         for(i=1;i<=m;i++){if(!(a[i] in n))exit 1;printf "\t%d",n[a[i]]}}' "$tag.s" >> members.tsv
    printf '\t%s\n' "$(sha256sum "$tag.o"|cut -c1-64)" >> members.tsv
   done
  done
 done
done
awk 'NR>1 && ($5!=1 || $6!=1 || $7!=1 || $8!=0 || $9!=2 || $10!=2) {exit 1} END{if(NR!=17)exit 1}' members.tsv
echo 'PASS six late-member access counts in 16 configurations'
