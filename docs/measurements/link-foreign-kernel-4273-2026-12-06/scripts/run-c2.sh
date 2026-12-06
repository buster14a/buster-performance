#!/bin/bash
cd ~/buster-fast-bench/4273-opencode
scripts/build-variant.sh head-abc2 abc2.patch
[ -x bin/compiler-head-abc2 ] || exit 1
cat > queue-c2.txt <<'EOQ'
scripts/map-experiment2.sh synthcpp_g 5; scripts/map-experiment2.sh synth_g 7
EOQ
scripts/queue.sh queue-c2.txt "mapped output experiment, new files"
