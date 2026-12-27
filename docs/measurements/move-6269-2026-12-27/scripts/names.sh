#!/bin/bash
# names.sh COMMIT OUT: the patch that makes the renamed parent of COMMIT. In the five files that hold a program's name in a string, each such line gets the new names
S=/tmp/claude-0/s/807251852245/scratchpad; W=$S/namestree; F="src/buster/compiler/c_wavefront_opt.c tools/wavefront/wf_cc.c tools/wavefront/wf_cxx.c tools/wavefront/wf_opt_cc.c tools/wavefront/wf_opt_record.c"
G=/home/user/wt-mod2; git -C $G worktree remove --force $W 2>/dev/null; rm -rf $W; git -C $G worktree add -q --detach $W "$1" && cd $W || exit 1
# no other file that ends up in a shipped program has one
O=$(grep -lE '"[^"]*buster-wf-(cc|opt|cxx)' tools/wavefront/*.c tools/wavefront/*.h src/buster/compiler/*.[ch] | sort | tr '\n' ' ')
sed -i -E '/"[^"]*buster-wf-(cc|opt|cxx)/s/buster-wf-(cc|opt|cxx)/buster-\1/g' $F; git diff > "$2"; echo "$(grep -c '^+[^+]' "$2") lines in $(git diff --name-only | wc -l) files; files with such a string: $O"
git -C $G worktree remove --force $W
