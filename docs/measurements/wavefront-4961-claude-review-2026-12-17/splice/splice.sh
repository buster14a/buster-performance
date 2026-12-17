#!/bin/sh
# Usage: sh splice.sh BUSTER_WF_CC
# BUSTER_WF_CC: the production static driver from buster main 972214c8 (see ../wide/wide.sh for the build line).
# Part 1 compares defined symbols; part 2 links each object with a clang-built harness and prints a value.
set -u
WF=$1
echo "# driver sha256 $(sha256sum "$WF" | cut -d' ' -f1)"
echo "# $(clang --version | head -1)"
echo; echo "## symbols defined (nm), buster-wf-cc | clang, both at -std=c17 -c"
for f in s01_skipped_endif.c s02_skipped_else.c s03_hash_split.c s10_skipped_elif.c s11_spaced.c s12_nested.c s13_crlf.c s14_splice_after.c s09_active_endif.c s06_defined_name.c t03_line_comment.c; do
    "$WF" -std=c17 -c $f -o ${f%.c}_wf.o 2>/dev/null; e1=$?
    clang -std=c17 -c $f -o ${f%.c}_cl.o 2>/dev/null; e2=$?
    a=$(nm ${f%.c}_wf.o | awk '{print $NF}' | sort | tr '\n' ' ')
    b=$(nm ${f%.c}_cl.o | awk '{print $NF}' | sort | tr '\n' ' ')
    printf '%-24s exit %d [%s] | exit %d [%s] %s\n' $f $e1 "$a" $e2 "$b" "$( [ "$a" = "$b" ] || echo DIFFERS)"
done
echo; echo "## values through a clang harness, buster-wf-cc | clang"
sh run_t.sh "$WF"
