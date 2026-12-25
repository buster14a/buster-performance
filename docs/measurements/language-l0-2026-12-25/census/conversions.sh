#!/bin/sh
# How often numbers convert by themselves in five of buster's files, from clang's syntax tree (needs clang and python3).
# usage: conversions.sh CHECKOUT > conversions.txt
cd "$1" || exit 1
flags="-std=gnu17 -Isrc -fwrapv -funsigned-char -mavx512f -mavx512bw -mavx512vl -mavx512dq -mavx512cd -mavx512vbmi -mavx512vbmi2
 -mavx512bitalg -mavx512vpopcntdq -mgfni -mvaes -mvpclmulqdq -mbmi -mbmi2 -mlzcnt -mpopcnt -mpclmul -maes -msha -madx"
for file in src/buster/compiler/inflate.c src/buster/compiler/parallel.c src/buster/compiler/foreign_gc.c tools/ci/style.c tools/ci/inventory.c; do
    # shellcheck disable=SC2086
    clang $flags -fsyntax-only -Xclang -ast-dump=json "$file" 2>/dev/null | python3 -I -c '
import collections, json, sys
counts = collections.Counter()
def kind(node):
    t = node.get("type", {})
    return t.get("desugaredQualType", t.get("qualType", "")).replace("const ", "").replace("volatile ", "")
def outside(place):
    return any("includedFrom" in p for p in (place, place.get("spellingLoc", {}), place.get("expansionLoc", {})))
WIDTH = {"unsigned char": 8, "char": 8, "signed char": 8, "short": 16, "unsigned short": 16, "int": 32, "unsigned int": 32, "long": 64,
         "unsigned long": 64, "long long": 64, "unsigned long long": 64, "float": 132, "double": 164}
stack = [(json.load(sys.stdin), False)]
while stack:
    node, inside = stack.pop()
    if node.get("kind") == "FunctionDecl":
        inside = not outside(node.get("loc", {})) and not outside(node.get("range", {}).get("begin", {}))
    if inside:
        counts["operators"] += node.get("kind") == "BinaryOperator"
        if node.get("kind") == "ImplicitCastExpr" and node.get("castKind") in ("IntegralCast", "IntegralToFloating", "FloatingCast"):
            inner = node.get("inner", [{}])[0]
            literal = inner.get("kind") in ("IntegerLiteral", "CharacterLiteral", "FloatingLiteral")
            a, b = WIDTH.get(kind(inner)), WIDTH.get(kind(node))
            promotion = a in (8, 16) and b == 32
            counts["conversions of a value to another width"] += not literal and a is not None and b is not None and a != b and not promotion
            counts["promotions to int, literals, bools and enums"] += literal or promotion or a is None or b is None
    stack.extend((child, inside) for child in node.get("inner", []))
print("%-36s operators %4d, conversions of a value to another width %3d = %.1f in 100" % (sys.argv[1], counts["operators"],
      counts["conversions of a value to another width"], 100 * counts["conversions of a value to another width"] / max(1, counts["operators"])))' "$file"
done
