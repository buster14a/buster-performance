#!/bin/bash
set -eu
cd "$(dirname "$0")"; . ./common.sh

(cd probe4 && "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o ../bin/cc-probe4)
wait; sha256sum bin/*probe4; echo build4 ok
