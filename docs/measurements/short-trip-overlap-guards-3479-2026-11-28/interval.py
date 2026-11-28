import random
def check(bits,length,d):
    mask=(1<<bits)-1
    before=(-d & mask)>=length and d>=length
    after=(d-length & mask)<=(-2*length & mask)
    assert before==after,(bits,length,d)
n=0
for bits in range(2,11):
    for length in range(1,1<<(bits-1)):
        for d in range(1<<bits):
            check(bits,length,d)
            n+=1
r=random.Random(3479)
for length in [1<<k for k in range(59)] + [r.randrange(1,1<<59) for _ in range(50000)]:
    for d in [0,length-1,length,length+1,-length-1,-length,1-length,-1,r.getrandbits(64)]:
        check(64,length,d%2**64)
        n+=1
print(n,'modular interval checks passed')
