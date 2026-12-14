#!/bin/bash
# The diagnostic builds of eb0 and eh4, then perf of four rows by each.
cd ~/buster-fast-bench/3453-claude-epic/eh || exit 1
rm -f chain5.status
./mkd.sh eb0; ./mkd.sh eh4
if [ "$(cat mkd-eb0.status)" = ok ] && [ "$(cat mkd-eh4.status)" = ok ]; then
    ./pe.sh eb0 0 1024 6000 executable_eh_frame_fdes
    ./pe.sh eh4 0 1024 6000 executable_eh_frame
    ./pe.sh eb0 0 1 6000 executable_eh_frame_fdes
    ./pe.sh eh4 0 1 6000 executable_eh_frame
    ./pe.sh eb0 5 2 6000 executable_eh_frame_fdes executable_eh_frame_walk
    ./pe.sh eh4 5 2 6000 executable_eh_frame executable_eh_frame_stop executable_eh_frame_cies
    ./pe.sh eb0 1 2 6000 executable_eh_frame_fdes executable_eh_frame_walk
    ./pe.sh eh4 1 2 6000 executable_eh_frame executable_eh_frame_stop executable_eh_frame_cies
fi
echo done > chain5.status
