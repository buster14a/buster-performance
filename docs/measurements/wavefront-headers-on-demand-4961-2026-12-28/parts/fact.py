# fact.py: the design: prints ARM and its -D flags; parts in order of the columns
parts='stride2 num2 flat1 press4 weft2 seed2 wave1 logic3 mesh1 map3 neon shelf10'.split()
cols=[1,2,4,8,7,11,13,14,3,5,6,9]
for i in range(32):
    f=[(bin((i&15)&c).count('1')&1)^(i>>4) for c in cols]
    print('f%02d'%i,' '.join('-DNO_'+p for p,o in zip(parts,f) if o))
