#!/bin/bash
# fragwatch.sh: for up to three hours, when the Normal zone has at most one free block of 2 MB or more, the tape path
# with and without asking for huge pages (k2 asks, k5 takes what every mapping gets), a hold each time, three times at
# most. /proc/buddyinfo's line before and after each reading.
cd "$(dirname "$0")"
runs=0
for i in $(seq 1 540); do
  free=$(awk '/Normal/ { print $(NF-1) + $NF }' /proc/buddyinfo)
  if [ "$free" -le 1 ]; then
    runs=$((runs + 1))
    { echo "== reading $runs at $(date -u +%H:%M:%S), free blocks of 2 MB or more: $free"; tail -1 /proc/buddyinfo; } >> fragwatch.log
    ../lock.sh 'the tape path with memory in pieces: k2 and k5' ./stat.sh k2 k5 > fragwatch-$runs.log 2>&1
    { tail -1 /proc/buddyinfo; grep -E '^==|cycles:u|cycles:k|page-faults|elapsed' fragwatch-$runs.log | cut -c1-70; } >> fragwatch.log
    [ $runs -ge 3 ] && break
    sleep 120
  fi
  sleep 20
done
echo done >> fragwatch.log
