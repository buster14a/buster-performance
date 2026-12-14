#!/bin/bash
# var3k.sh: after var3.sh, the K1 planted fault (front_raw_names_open's lazy scan emptied: every lazy macro's hint
# "no") as a zen5 build, var-K1, for its cost on the intrinsic units (it survives the tests: tape_cc_defer defers the
# same bodies by their expanded attributes, so objects stay right and piped equals plain).
set -u
L=/home/user/buster/build/selfhost-4252
W=/home/user/buster/build/wt-head
until grep -q "variants done" "$L/var3.log"; do sleep 20; done
git -C "$W" checkout -q -- src || exit 1
python3 - "$W" <<'PY'
import sys
p = sys.argv[1] + '/src/buster/compiler/c_tape_front.c'
s = open(p).read()
old = '        names->at = q;\n    }\n}'
assert s.count(old) == 1
open(p, 'w').write(s.replace(old, '        names->at = q == q + 1 ? q : NULL;\n    }\n}'))
PY
git -C "$W" diff --stat | tail -1
"$L/zen5-build.sh" "$W" > "$L/var-K1.log" 2>&1; st=$?
echo "K1 zen5 build=$st $(date -u +%T)"
[ $st = 0 ] && cp --reflink=never "$W/build/compiler" "$L/binp2/var-K1"
git -C "$W" checkout -q -- src
echo k1 done
