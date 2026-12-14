#!/bin/bash
# #3826: the harnesses' images from ../kernels/objects.sh's objects (OBJECTS), by #3479's scripts: the 8 KB harness
# (build-full.sh: main, cand and clang -O2 at both targets, four placements) into OUT/full-images, and the matched-entry
# short-call harness at znver5 (build.py: scalar, main and cand, one image per entry residue) into OUT/znver5.
# Usage: build.sh OBJECTS OUT
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
objects=$(cd "$1" && pwd); out=$(mkdir -p "$2" && cd "$2" && pwd)
source=$here/../../short-trip-matmul-registers-3479-2026-11-30
(cd "$source/full" && bash build-full.sh "$objects" "$out/full-images")
rm -rf "$out/short" && cp -r "$source/harness" "$out/short"
(cd "$out/short" && python3 build.py znver5 scalar="$objects/scalar-znver5.o" main="$objects/main-znver5.o" cand="$objects/cand-znver5.o")
mv "$out/short/znver5" "$out/znver5" && rm -rf "$out/short"
(cd "$out" && sha256sum znver5/bench-* > short-images.sha256)
