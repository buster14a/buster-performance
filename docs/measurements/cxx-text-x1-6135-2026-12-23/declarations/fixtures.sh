#!/bin/bash
# Writes tests/wavefront/cxx/*.decls of a buster checkout from clang's syntax tree. usage: fixtures.sh BUSTER PLUGIN
set -euo pipefail
for f in "$1"/tests/wavefront/cxx/decls-*.cpp; do
    [ "${f##*/}" = decls-circles.cpp ] && continue # no valid program: its list is the index's own
    std=$(head -1 "$f" | sed 's|// std: ||; s| .*||')
    CXX_DECLS=raw.txt clang++ -std="$std" -Wno-everything -fplugin="$(realpath "$2")" -fsyntax-only "$f" || true # one has an error on purpose
    LC_ALL=C sort -k1n -k2 raw.txt > "${f%.cpp}.decls"
done
