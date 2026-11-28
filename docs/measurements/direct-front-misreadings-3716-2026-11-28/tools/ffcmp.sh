#!/bin/bash
# ffcmp.sh FILE: clangcmp with the options a fuzz case's flags name (fN: 1 small, 2 C23, 4 strict)
f=$1; fl=${f##*-f}; fl=${fl%.c}; o=""
[ $((fl & 1)) -ne 0 ] && o="$o --small"
[ $((fl & 2)) -ne 0 ] && o="$o --c23"
[ $((fl & 4)) -ne 0 ] && o="$o --strict"
echo "$f: $(TOK=${TOK:-tokdump-head} $(dirname "$0")/clangcmp.sh "$f" $o)"
