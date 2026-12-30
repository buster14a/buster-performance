# decls.py N [plain]: one declaration of N `const` pointers, each of which goes into a static object
import sys
n=int(sys.argv[1]); plain=len(sys.argv)>2
print('int printf(const char*, ...);\nint main(void) { int same = 0;')
if plain: print('const int %s;'%', '.join('d%d = %d'%(i,i) for i in range(n))); print('\n'.join('{ static int k = d%d; same += k == d%d; }'%(i,i) for i in range(n)))
else: print('const char %s;'%', '.join('*const d%d = "d%d"'%(i,i) for i in range(n))); print('\n'.join('{ static const char* k = d%d; same += k == d%d; }'%(i,i) for i in range(n)))
print('printf("%d\\n", same); return 0; }')
