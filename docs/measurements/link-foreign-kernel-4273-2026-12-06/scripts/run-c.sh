#!/bin/bash
cd ~/buster-fast-bench/4273-opencode
while pgrep -u david -f "run-[b].sh" > /dev/null; do sleep 5; done
scripts/build-variant.sh head-abc abc.patch
[ -x bin/compiler-head-abc ] || exit 1
cat > queue-c.txt <<'EOQ'
scripts/map-experiment.sh synthcpp_g 5
scripts/map-experiment.sh synth_g 7; scripts/map-experiment.sh buster_self 7; scripts/map-experiment.sh synthcpp_o 7; scripts/map-experiment.sh synth_o 7
EOQ
scripts/queue.sh queue-c.txt "mapped output experiment"
