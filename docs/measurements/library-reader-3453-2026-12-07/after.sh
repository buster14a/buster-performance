#!/bin/bash
# after.sh COMMAND...: runs the command once no fchain.sh of this directory is running, so that one chain waits for
# the lock at a time.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
while [ -n "$(pgrep -u david -f '^/bin/bash ./fchain.sh')" ]; do sleep 5; done
exec "$@"
