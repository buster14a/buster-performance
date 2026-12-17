import sys
kind, n = sys.argv[1], int(sys.argv[2])
if kind == 'obj':
    print('#define B000 0')
    for i in range(1,n+1): print('#define B%03d (B%03d + 1)'%(i,i-1) if i>=100 or True else '')
    print('int f(void) { return B%03d; }'%n)
elif kind == 'fn':
    print('#define F000(x) x')
    for i in range(1,n+1): print('#define F%03d(x) (F%03d(x) + 1)'%(i,i-1))
    print('int f(void) { return F%03d(0); }'%n)
elif kind == 'if':
    print('#define B000 0')
    for i in range(1,n+1): print('#define B%03d (B%03d + 1)'%(i,i-1))
    print('#if B%03d == %d\nint f(void) { return %d; }\n#else\nint f(void) { return -1; }\n#endif'%(n,n,n))
elif kind == 'arg':
    # object chain used as function argument
    print('#define B000 0')
    for i in range(1,n+1): print('#define B%03d (B%03d + 1)'%(i,i-1))
    print('#define ID(x) x\n#define ID2(x) ID(x)')
    print('int f(void) { return ID2(B%03d); }'%n)
