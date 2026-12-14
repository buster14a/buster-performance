#!/usr/bin/env bash
set -euo pipefail

# Run from the build checkout, with a retained benchmark-link dynamic PIE fixture.
fixture=$(realpath "$1")
lanes=$2
baseline=build/compiler.before
updated=build/compiler
output="$fixture/link-foreign"
reference="$fixture/baseline.sha256"
interpreter=$(readelf -l "$output" | sed -n 's/.*Requesting program interpreter: \([^]]*\)\].*/\1/p')
test -n "$interpreter"
gcc_dir=$(dirname "$(cc -print-file-name=crtbeginS.o)")
lib_dir=$(dirname "$(realpath "$(cc -print-file-name=Scrt1.o)")")
objects=("$fixture"/objects/unit_*.o)
for ((i = 0; i < ${#objects[@]}; i++)); do
    objects[i]="$fixture/objects/unit_$i.o"
done
arguments=(link-foreign "--lanes=$lanes" --hash-style=gnu --build-id --eh-frame-hdr -m elf_x86_64 -z now --no-gc-sections
           -pie -dynamic-linker "$interpreter" -o "$output" "$lib_dir/Scrt1.o" "$lib_dir/crti.o" "$gcc_dir/crtbeginS.o"
           "-L$gcc_dir" "-L$lib_dir" "${objects[@]}" -lgcc --as-needed -lgcc_s --no-as-needed -lc -lgcc
           --as-needed -lgcc_s --no-as-needed "$gcc_dir/crtendS.o" "$lib_dir/crtn.o")
for binary in "$baseline" "$updated"; do
    "$binary" "${arguments[@]}"
    sha256sum --check "$reference"
    "$output" | cmp - "$fixture/output"
done
"$updated" time-runs --runs 31 --warmups 3 --build baseline "$baseline" --build changed "$updated" --list "${arguments[@]}"
sha256sum --check "$reference"
"$output" | cmp - "$fixture/output"
