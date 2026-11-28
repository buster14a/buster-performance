#!/bin/bash
# emit-hash.sh TREE LENGTH: the hash of every emitter form (emit_forms.c, emit_hash.c) with TREE's c_direct.c, as
# test-direct's c_direct_test_emit takes it. LENGTH is the text's length in that tree's FastObj: main's
# `((obj)->text.len)`, the change's `fast_text_offset((obj), (obj)->text_at)`. Main's printed the frozen hash.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
tree=$1; length=$2
work=$(mktemp -d)
{
    echo '#define _GNU_SOURCE'
    echo '#include "buster/compiler/c_direct.c"'
    echo '#define c_direct_test_emit_forms c_direct_test_emit_forms_record'
    echo '#define c_direct_test_emit_hash c_direct_test_emit_hash_record'
    echo "#define BUSTER_TEST_TEXT_LENGTH(obj) $length"
    cat "$here/emit_forms.c" "$here/emit_hash.c"
    echo 'int main(void) { printf("%016llx\n", (unsigned long long)c_direct_test_emit_hash_record()); return 0; }'
} > "$work/emit.c"
cd "$tree"
PATH="$(bash tools/ci/session-toolchain.sh stage):$PATH"
clang -march=znver5 -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF \
    -DBUSTER_EXECUTABLE_UNIT -DBUSTER_HOST_STATIC=1 -O1 -static "$work/emit.c" -o "$work/emit"
"$work/emit"
rm -rf "$work"
