import sys
n = int(sys.argv[1]); left = sys.argv[2]
e = 'h'
for _ in range(n):
    e = '(%s, (V)%s())' % (left, e)
print('typedef void *(*V)(void); V h; int f(int x){ switch (x) { case 1: ((void (*)(void))' + e + ')(); __attribute__((fallthrough)); case 2: return 0; } return 0; }')
