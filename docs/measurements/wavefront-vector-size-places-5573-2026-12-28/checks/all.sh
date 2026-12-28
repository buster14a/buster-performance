# Runs every matrix: BASECC, BCC and BOPT are main's buster-cc, the head's and the head's buster-opt.
xz -dkc operands.tsv.xz > operands.tsv
for t in positions alignment conversions conditional alias unevaluated operands; do
    python3 run.py $t.tsv work-$t 2>&1 | sed "s|$PWD/||g" > $t.txt
    echo "$t: $(tail -1 $t.txt)"
done
python3 members.py > members.txt
echo "members: $(tail -1 members.txt)"
