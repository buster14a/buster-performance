#!/bin/bash
# mk.sh NAME SRCDIR [extra flags]: the record's regaudit harness over SRCDIR's tape unit, plain (the product's
# generator, REGAUDIT_PLAIN), with the 9700X job's clang. bin/regaudit-NAME.
set -euo pipefail
W=$(cd "$(dirname "$0")" && pwd)
name=$1; src=$2; shift 2
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p "$W/bin"
"$clang" -march=native -O1 -g -I"$src" -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wextra -Werror -DREGAUDIT_PLAIN "$@" "$W/regaudit.c" -o "$W/bin/regaudit-$name"
ls -la "$W/bin/regaudit-$name"
