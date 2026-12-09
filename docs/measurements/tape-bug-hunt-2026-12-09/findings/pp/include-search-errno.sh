#!/bin/sh
# A search directory's entry that can't be opened for a reason other than "no such file" is a fatal error for clang
# and --no-tape; the tape path goes on to the next directory (ELOOP) or answers "not there" (ENAMETOOLONG).
C=${C:-$(dirname "$0")/../../compiler-release}
C=$(realpath "$C")
T=$(mktemp -d); cd "$T" || exit 1
mkdir a b && ln -s x.h a/x.h && echo '#define V 1' > b/x.h
printf '#include <x.h>\nint v = V;\n' > loop.c
BUSTER_TEST_TAPE_BAILS=$T/bails $C -c -Ia -Ib loop.c -o t.o; echo "loop: tape rc=$? leaves=$(cat bails 2>/dev/null | wc -l)"
$C --no-tape -c -Ia -Ib loop.c -o n.o 2>&1 | head -1; clang -c -Ia -Ib loop.c -o c.o 2>&1 | head -1
python3 -c "open('long.c','w').write('#if __has_include(\"%s.h\")\nint v = 2;\n#else\nint v = 1;\n#endif\n' % ('n'*300))"
rm -f bails; BUSTER_TEST_TAPE_BAILS=$T/bails $C -c long.c -o t.o; echo "long: tape rc=$? leaves=$(cat bails 2>/dev/null | wc -l)"
$C --no-tape -c long.c -o n.o 2>&1 | head -1 | cut -c1-60; clang -c long.c -o c.o 2>&1 | head -1 | cut -c1-60
rm -rf "$T"
