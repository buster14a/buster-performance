#!/usr/bin/env bash
# layout.sh: base plus the two new WfEngine bools only (no logic), built as arm "lay"; then musl user counts base/lay/new at p0.
set -euo pipefail
DIR=~/buster-fast-bench/5331-claude
cd "$DIR"
rm -rf lay && git -C base worktree add -f -q --detach "$DIR/lay" 972214c823a577a34f2f395fe4cd633c82a9c16e 2>/dev/null || true
sed -i 's/^    bool lex_stopped_at_dir;$/    bool lex_stopped_at_dir;\n    bool pp_if_counter_stop;\n    bool pp_elif_resume;/' lay/src/buster/compiler/c_wavefront_base.h
grep -n -A2 "bool lex_stopped_at_dir;" lay/src/buster/compiler/c_wavefront_base.h
