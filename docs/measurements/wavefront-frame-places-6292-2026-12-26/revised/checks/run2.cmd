set -eu
set -e; for p in 0 3 6; do kit/lock s-guard-$p kit/whole s-guard-$p "main2 shared" "$p" 25 st arithmetic calls closures strings tables rad; done
set -e; for range in 1 8 40; do rounds=4; layouts=$(seq "$range" "$((range+31))"|paste -sd" "); if [[ $range == 1 ]]; then layouts=1; rounds=16; fi; kit/lock "s-extra-$range" kit/whole "s-extra-$range" "main2 shared" "$layouts" "$rounds" calls closures strings tables arithmetic; done
kit/campaign "main2 shared" second "0 2 4 6" "1 3 5 7"
