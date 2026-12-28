#!/bin/bash
# trial.sh BUSTER MODULES: moves the definitions in a worktree BUSTER/build/trial, makes the edits by hand (hand.py), and accounts for every definition.
# BUSTER has build/restructure, built from its own src/buster/tools/ci/restructure.c, and MODULES is the `modules` of the same tree, linked with the
# pinned libclang 23.1.4. CLANG names the pinned clang.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
modules=$(realpath "$2")
cd "$1"
builds=src/buster/tools/ci/modules-builds.txt
git worktree add --quiet --detach build/trial HEAD
build/restructure apply --staged build/trial > build/apply.txt 2>&1
(cd build/trial && python3 "$here/hand.py")
"$modules" --builds $builds raw > build/old.txt
"$modules" --builds $builds --root build/trial raw > build/new.txt
build/restructure account . build/old.txt build/trial build/new.txt
