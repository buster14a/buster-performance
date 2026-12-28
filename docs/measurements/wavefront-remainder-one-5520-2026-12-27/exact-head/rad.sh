cd ~/buster-fast-bench/6609-claude; R=https://github.com/buster14a/buster/pull/6611
t(){ bash turn.sh "$@"; sleep 20; }
t rad-a2 $R "base unit" "0 3 6 1" 25 rad
t rad-b2 $R "base unit" "2 4 5 7" 25 rad
t link-a2 $R "base unit" "0 3" 25 link
t link-b2 $R "base unit" "6" 25 link
echo RADALL >> logs/all
