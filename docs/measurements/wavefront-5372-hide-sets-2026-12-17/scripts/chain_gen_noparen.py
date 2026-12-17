import sys
kind, n = sys.argv[1], int(sys.argv[2])
print('#define B000 0')
for i in range(1,n+1): print('#define B%03d B%03d + 1'%(i,i-1))
if kind == 'if':
    print('#if B%03d == %d\nint f(void) { return %d; }\n#else\nint f(void) { return -1; }\n#endif'%(n,n,n))
elif kind == 'arg':
    print('#define ID(x) x\n#define ID2(x) ID(x)\nint f(void) { return ID2(B%03d); }'%n)
else:
    print('int f(void) { return B%03d; }'%n)
