#!/bin/sh
# Builds the token dump census.py reads: prepare.sh WORKDIR, then python3 -I census.py WORKDIR/kinds.txt
set -eu
D=${1:?work directory}
mkdir -p "$D/src"
cd "$D"
curl -sS -o sq.zip https://www.sqlite.org/2025/sqlite-amalgamation-3500400.zip
unzip -q -o sq.zip -d src
echo "e3f5d6901e7492af4a1fc8c4d745cae84c264942524c3fbfc02b82a5ca8818c8  src/sqlite-amalgamation-3500400/sqlite3.c" | sha256sum -c -
clang -E -P src/sqlite-amalgamation-3500400/sqlite3.c -o sq.i
clang -fsyntax-only -Xclang -dump-tokens -x cpp-output sq.i 2>&1 >/dev/null | awk '{ if ($1 == "identifier") print $1, $2; else print $1 }' > kinds.txt
wc -l kinds.txt
sha256sum kinds.txt
