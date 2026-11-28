#!/bin/bash
# mk.sh: the prototype with CI's clang, for this machine (machine.native, to check here) and for the 9700X (machine).
set -euo pipefail
cd "$(dirname "$0")"
PATH="$(cat /home/user/work/toolchain.path 2>/dev/null || true):$PATH"
flags=(-O3 -g -Wall -Wextra -Wno-unused-function -fno-strict-aliasing -static ${EXTRA_FLAGS:-})
clang -march=native "${flags[@]}" machine.c -o machine.native
clang -march=znver5 "${flags[@]}" machine.c -o machine
