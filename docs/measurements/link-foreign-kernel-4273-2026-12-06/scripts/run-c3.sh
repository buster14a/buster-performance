#!/bin/bash
cd ~/buster-fast-bench/4273-opencode
scripts/build-variant.sh head-abc3 abc3.patch
[ -x bin/compiler-head-abc3 ] || exit 1
cat > queue-c3.txt <<'EOQ'
scripts/map-experiment3.sh synthcpp_g 5; scripts/map-experiment3.sh synth_g 7; scripts/map-experiment3.sh buster_self 7
scripts/map-experiment3.sh synthcpp_o 7; scripts/map-experiment3.sh synth_o 7
EOQ
scripts/queue.sh queue-c3.txt "mapped output experiment, a lane's munmap"
