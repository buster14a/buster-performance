#!/usr/bin/env bash
# Builds the compiler with one fault planted and keeps the executable: plant.sh NAME FILE OLD NEW
set -u
name=$1; file=$2; old=$3; new=$4
python3 - "$file" "$old" "$new" <<'PY'
import sys
p, old, new = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(p).read()
assert s.count(old) == 1, (p, old, s.count(old))
open(p, 'w').write(s.replace(old, new))
PY
if ./build.sh --config Release > plant-build.log 2>&1; then cp build/compiler "$(dirname "$0")/$name"; echo "built $name"; else echo "nobuild $name"; fi
git checkout -q -- "$file"
