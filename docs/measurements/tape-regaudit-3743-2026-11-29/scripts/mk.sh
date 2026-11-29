#!/bin/bash
# mk.sh NAME SRCDIR [extra flags]: the audit harness over SRCDIR's tape unit, with the 9700X job's clang.
set -euo pipefail
W=$(cd "$(dirname "$0")" && pwd)
name=$1; src=$2; shift 2
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p "$W/bin"
"$clang" -march=native -O1 -g -I"$src" -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wextra -Werror "$@" "$W/regaudit.c" -o "$W/bin/regaudit-$name"
ls -la "$W/bin/regaudit-$name"
