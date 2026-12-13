#!/bin/bash
# Builds for buster#4991 (graft): the production driver at #4982's head (base) and at the graft branch, the graft
# driver, its gates and its bench. Run under exclusive.sh.   build3.sh TREE [SUFFIX]
set -e
R=~/buster-fast-bench/4991-claude
T=$1; SFX=$2
mkdir -p $R/bin
CF="-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static"
[ -f $R/bin/buster-wf-cc-base ] || (cd $R/base-7215790f && clang $CF -Isrc -I$R/$T/src tools/wavefront/wf_cc.c -o $R/bin/buster-wf-cc-base)
cd $R/$T
clang $CF -Isrc tools/wavefront/wf_cc.c -o $R/bin/buster-wf-cc$SFX
clang $CF -g -Isrc tools/wavefront/wf_graft.c -o $R/bin/buster-wf-graft$SFX
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_graft_gates.c -o $R/bin/wf_graft_gates$SFX
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_graft_bench.c -o $R/bin/wf_graft_bench$SFX
clang -O2 -Wall -Wextra -Werror -static tools/wavefront/wf_graft_client.c -o $R/bin/buster-wf-graft-client$SFX
ls -la $R/bin; sha256sum $R/bin/*
