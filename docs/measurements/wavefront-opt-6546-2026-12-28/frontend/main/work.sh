#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use the production revision's own work counters and checks.
set -euo pipefail
export LC_ALL=C BUSTER_TOOLCHAIN=path
if [[ $# != 2 ]]; then
    echo "usage: bash work.sh MAIN_SOURCE NEW_DIRECTORY" >&2
    exit 2
fi
root=$(realpath -e -- "$1")
out=$(realpath -m -- "$2")
mkdir -- "$out"
cd "$root"
mapfile -d '' -t host < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
[[ ${#host[@]} -gt 3 ]]
cc=(clang "${host[@]}" -std=c17 -O1 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror -Isrc)
cat > "$out/driver-work.c" <<'END'
#define main test_driver_main
#include <tests/compiler/driver.c>
#undef main
int main(void)
{
    return !(wf_test_redeclared_work() && wf_test_member_work() && wf_test_const_string_work() && wf_test_type_work_run());
}
END
"${cc[@]}" "$out/driver-work.c" -lm -o "$out/engine"
"$out/engine"
"${cc[@]}" -Wno-unused-function src/tests/compiler/opt/opt.c -lm -o "$out/opt"
"$out/opt" --opt1
"$out/opt" --ir
