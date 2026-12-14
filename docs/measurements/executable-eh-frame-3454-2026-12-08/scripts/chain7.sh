#!/bin/bash
# The diagnostic build of eh5, then the loads without a forwarded store in three rows of it and of eb0.
cd ~/buster-fast-bench/3453-claude-epic/eh || exit 1
rm -f chain7.status
./mkd.sh eh5
if [ "$(cat mkd-eh5.status)" = ok ]; then
    ./ps.sh eh5 5 2 6000
    ./ps.sh eb0 5 2 6000
    ./ps.sh eh5 0 1 6000
    ./ps.sh eb0 0 1 6000
    ./ps.sh eh5 0 16 6000
    ./ps.sh eb0 0 16 6000
fi
echo done > chain7.status
