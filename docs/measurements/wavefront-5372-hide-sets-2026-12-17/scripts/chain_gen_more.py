import sys
kind, n = sys.argv[1], int(sys.argv[2])
if kind == 'garg':   # function-like chain without parens inside an argument
    print('static int G%04d(int x) { return x; }' % n)
    print('#define G0000(x) G%04d(x)' % n)
    for i in range(1, n+1): print('#define G%04d(x) G%04d(x) + 1' % (i, i-1))
    print('#define ID(x) x\n#define ID2(x) ID(x)\nint f(void) { return ID2(G%04d(1)); }' % n)
elif kind == 'apply':  # name reached through n levels, applied
    print('#define TW(x) ((x) * 2)\n#define N0000 TW')
    for i in range(1, n+1): print('#define N%04d N%04d' % (i, i-1))
    print('#define AP(f, v) f(v)\nint f(void) { return AP(N%04d, 3); }' % n)
elif kind == 'nest':  # nested function-like invocations in arguments: F(F(F(...)))
    print('#define F(x) (x + 1)')
    e = '0'
    for i in range(n): e = 'F(' + e + ')'
    print('int f(void) { return %s; }' % e)
elif kind == 'mix':   # object chain whose bottom is a function-like call taking the chain's name
    print('#define K(x) x')
    print('#define C0000 K(C%04d)' % n)
    for i in range(1, n+1): print('#define C%04d C%04d' % (i, i-1))
    print('static int C%04d = 5;\nint f(void) { return C%04d; }' % (n, n))
