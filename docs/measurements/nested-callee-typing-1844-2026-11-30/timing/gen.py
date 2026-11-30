import sys
n = int(sys.argv[1]); variant = sys.argv[2] if len(sys.argv) > 2 else 'comma'
e = 'h'
for _ in range(n):
    if variant == 'comma':
        e = '(0, (V)' + e + '())'
    elif variant == 'generic':
        e = '_Generic(0, int: (V)' + e + '())'
    elif variant == 'stmt':
        e = '({ (V)' + e + '(); })'
    elif variant == 'plain':
        e = '((V)' + e + '())'
fall = '' if (len(sys.argv) > 3 and sys.argv[3] == 'nofall') else ' __attribute__((fallthrough));'
print('typedef void *(*V)(void); V h; int f(int x){ switch (x) { case 1: ((void (*)(void))' + e + ')();' + fall + ' case 2: return 0; } return 0; }')
