cd ~/buster-fast-bench/6534-claude; L="arithmetic calls closures strings tables"; G=https://github.com/buster14a/buster/issues/6534
t(){ bash turn.sh "$@"; sleep 15; }
t goto-a $G "base head" "0 3 6 1" 25 $L
t goto-b $G "base head" "2 4 5 7" 25 $L
for i in 0 1 2 3; do t rand-$i $G "base head" "$(seq -s ' ' $((100+12*i)) $((111+12*i)))" 7 $L; done
echo ALL >> logs/all
