#!/bin/bash
# compile.sh DIR PROGRAM: every file of DIR alone, with that program's flags; errors in DIR/PROGRAM.err
D=$1; P=$2; S=/work; cd $D
H="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"
SW=$(python3 -I -c "
import json,shlex; print(' '.join(shlex.quote(x) for x in json.load(open('made.json'))['flags']['$P']))")
case $P in buster-ld) F="-O1 $H -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector";; *) F="-O1 $H -fno-strict-aliasing -std=gnu2x";; esac
mkdir -p o.$P; rm -f o.$P/*; export F SW P
one() { eval clang $F $SW -w -ferror-limit=0 -I. -c $1 -o o.$P/${1%.c}.o 2> o.$P/${1%.c}.err; }
export -f one
python3 -I -c "import json; print('\n'.join(json.load(open('made.json'))['files']))" > files.txt; cat files.txt | xargs -P 4 -I{} bash -c 'one {}'
n=0; for f in $(cat files.txt); do e=$(grep -c ' error: ' o.$P/${f%.c}.err); [ "$e" = 0 ] || { echo "$f: $e errors"; n=$((n+1)); }; done
echo "$P: $(wc -l < files.txt) files, $n with errors"
