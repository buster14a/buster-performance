#!/usr/bin/env bash
# Waits for the 9700X lock and runs sig9700x.sh; logs any signal so a killed waiter shows up in queue.log.
cd "$HOME/buster-fast-bench/5694-claude" || exit 1
for s in HUP INT TERM QUIT USR1 USR2; do trap "echo \"\$(date -Is) queue.sh got SIG$s\" >> queue.log" $s; done
echo "$(date -Is) queue.sh start pid $$" >> queue.log
EXCLUSIVE_OWNER=claude-5694-census EXCLUSIVE_TITLE="GVN signature census (buster#5694)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5694 \
  ~/buster-fast-bench/exclusive.sh ./sig9700x.sh > sig9700x.log 2>&1 < /dev/null
status=$?
echo "$(date -Is) queue.sh exclusive.sh exit $status" >> queue.log
