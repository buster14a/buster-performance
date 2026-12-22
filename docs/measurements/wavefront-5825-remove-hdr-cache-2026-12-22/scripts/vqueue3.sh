W=$HOME/buster-fast-bench/5825-claude; cd $W; P="base-p0 head-p0 base-p1040 head-p1040 base-p2096 head-p2096 base-p3136 head-p3136"
bash vpair2.sh $W sqlite3 15 pads $P; bash vpair2.sh $W musl1336 9 pads $P; bash vpair2.sh $W lnk 15 pads $P; bash vpair2.sh $W radbin 15 pads $P
bash vpair2.sh $W raddbg 9 pads $P; bash vpair2.sh $W ctest220 21 pads $P; bash vpair2.sh $W lua33 15 pads2 $P; bash vpair2.sh $W musl1336 9 pads2 $P; bash vpair2.sh $W sqlite3 15 pads2 $P
for c in sqlite3 lua33 musl1336 ctest220 raddbg radbin lnk; do bash counts.sh $W $c 10 counts; done; echo VDONE
