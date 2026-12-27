#!/bin/bash
# policy.sh DIR: every step of CI's policy job ("Measurement storage policy") on a checkout, compiled as strictly as there
S=/tmp/claude-0/s/807251852245/scratchpad; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH; cd "$1" || exit 1; T=$(mktemp -d); C="clang -std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing"; D=src/buster/tools/ci; bad=0
step() { local name=$1; shift; if bash -euo pipefail -c "$*" > $T/log 2>&1; then echo "  ok   $name"; else echo "  FAIL $name: $(grep -v '^ *$' $T/log | tail -2 | cut -c1-200 | tr '\n' '|')"; bad=$((bad + 1)); fi; }
step "no measurements here" '[ -z "$(git ls-files -- docs/measurements)" ]'
step "guides' sizes" "$C $D/guide-size.c -o $T/g && $T/g --self-test && $T/g check"
step "one return" "$C $D/single_return.c -o $T/r && git ls-files -z -- 'src/*.[ch]' ':!src/samples' ':!src/tests/tools/ci' | $T/r check"
step "style" "$C $D/style.c -o $T/s && $T/s self-test && git ls-files -z | $T/s check $D/style-allowed.txt"
step "nothing in old places" "$C $D/restructure.c -o $T/m && $T/m --self-test && $T/m check"
step "inventory" "$C $D/inventory.c -o $T/i && $T/i --self-test && $T/i check"
step "Git hooks" "$C .githooks/test-sign-off.c -o $T/h && $T/h"
step "tailnet hook" "$C .claude/hooks/test-join-tailnet.c -o $T/t && $T/t"
step "antigravity hooks" "$C .agents/hooks/test-antigravity-hooks.c -o $T/a && $T/a"
step "sign-offs" "$C $D/dco.c -o $T/d && $T/d audit --base $(git rev-parse origin/main) --head HEAD"
step "campaign step" "$C $D/campaign-step.c -o $T/c && $C $D/build-scenarios.c -o $T/b"
echo "policy: $bad failed"; rm -rf $T; exit $bad
