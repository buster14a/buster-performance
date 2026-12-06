#!/bin/bash
# after7.sh: start run8.sh when run7.sh (pid 1499750) has ended, so that one round of this study waits for the lock at a time.
while kill -0 1499750 2> /dev/null; do sleep 2; done
exec bash scripts/run8.sh /dev/shm/3743-claude-bodies/bin/base /dev/shm/3743-claude-bodies/bin/study3 run8
