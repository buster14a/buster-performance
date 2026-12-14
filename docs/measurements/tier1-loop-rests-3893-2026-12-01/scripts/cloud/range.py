import sys
# range.py TSV FUNCTION LO HI: per-instruction rows of FUNCTION between hex addresses
tsv, fn, lo, hi = sys.argv[1], sys.argv[2], int(sys.argv[3], 16), int(sys.argv[4], 16)
for ln in open(tsv):
    l = ln.rstrip('\n').split('\t')
    if l[0] == '#ins' and l[1] == fn and lo <= int(l[2], 16) <= hi:
        print('%s %s %8s  %s' % (l[2], l[3], l[5], l[6]))
