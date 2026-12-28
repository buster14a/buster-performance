# fact2.py: 32 runs for 7 switches, main effects free of pairs; `plain` (whole groups without masks) is a value of the source, not of a tag
parts='warp4 relas strtab kwguard ctrl offs plain'.split(); cols=[1,2,4,8,16,7,25]
for i in range(32):
    print('g%02d'%i,' '.join('-DNO_'+p for p,c in zip(parts,cols) if bin(i&c).count('1')&1))
