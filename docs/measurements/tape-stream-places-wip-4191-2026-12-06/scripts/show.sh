#!/bin/sh
# compact view of a --lowered / --print dump: names and entries on one line each function
awk '/\(lowered\)|\(tape\)|^[^ ].*: [A-Za-z_0-9]+ \(/ { if (line != "") print line; n=$0; sub(/^.*: /,"",n); line=n ":"; next }
     /^ +[0-9]+ [A-Z_0-9]+ / { k=$2; c=$3; v=$4; line = line " " $1 ":" k "." c "(" v ")"; next }
     /^counts/ { if ($0 !~ /labels=0 tables=0 lifetimes=0/) line = line " {" $0 "}" ; next }
     END { if (line != "") print line }' "$@" | sed 's/\.I32(/.(/g; s/CONST/C/g; s/LOCAL/L/g; s/BRANCH_FALSE/BF/g; s/BRANCH_TRUE/BT/g; s/STORE_GLOBAL/SG/g; s/GLOBAL/G/g; s/DISCARD/D/g; s/RETURN/RET/g; s/JUMP_VALUE/JV/g; s/SET_L/SETL/g; s/STORE_L/STL/g'
