#!/bin/bash
# freeze.sh BINDIR INPUTS OUT: the files of #5525's encoder corpus. BINDIR has wf_gates' build gate's binaries.
set -eu
B=$1; I=$2; O=$3; C=$I/corpus; T=$(mktemp -d); mkdir -p "$O"
# The corpus's own headers, so that SQLite's and Lua's files are the same on every host; RAD needs the host's X11 and GL.
H="-w -nostdinc -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/include -D__NO_INLINE__"
SQ="$H -I$C/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION=1"
"$B/buster-wf" --dump-mops "$O/sqlite3.wfo0" $SQ -c "$C/sqlite/sqlite3.c" -o "$O/sqlite3-O0.o"
"$B/buster-wf" --replay-mops "$O/sqlite3.wfo0"
"$B/wf_opt_corpus_test" --decode "$O/sqlite3-O0.o"
"$B/wf_opt_b1_test" --file "$C/sqlite/sqlite3.c" --dump-bin "$T/sqlite3.wfir" $SQ > "$T/log"
"$B/wf_opt_b1_test" --file "$(find $I/lua -name lvm.c)" --dump-bin "$T/lvm.wfir" $H -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX > "$T/log"
mkdir -p "$I/raddebugger/build"
(cd "$I/raddebugger/build"
 "$B/wf_opt_b1_test" --file ../src/raddbg/raddbg_main.c --dump-bin "$T/raddbg.wfir" --unity-lazy -w -mcx16 -DBUILD_DEBUG=1 \
    -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' \
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -D_Complex= -I../src -I../build -I/usr/include/freetype2 > "$T/log")
for n in sqlite3 lvm raddbg; do
    "$B/wf_opt_b2_test" --dump "$T/$n.wfir" --verify --dump-enc "$O/$n.wfenc" --quiet
    "$B/wf_opt_corpus_test" --verify-enc "$O/$n.wfenc" -o "$O/$n-ref.o"
done
"$B/wf_opt_enc_wide_test" --clang "$(command -v clang)" --dump-fixture "$O/synthetic.wfevex" --dump-asm "$O/synthetic.s" --dump-obj "$O/synthetic.o" --quiet
"$B/wf_opt_corpus_test" --compare "$O/synthetic.s" "$O/synthetic.o"
rm -r "$T"
