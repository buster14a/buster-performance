# scale.py N SAME: N callers of one internal function with distinct constant arguments (as Cuik's tests/degen.lua makes them); SAME: a second argument that is 7 everywhere
import sys
n=int(sys.argv[1])
print('extern int ext(int, int);\nstatic __attribute__((noinline)) int callee(int x, int same, int (*f)(int, int)) { if (same == 7) return f(x, 1); return f(x, 2) + f(x + 1, 3); }')
for i in range(n): print(f'int caller{i}(void) {{ return callee({i}, 7, ext); }}')
