import itertools
Z=['(void*)0','(void*)(0 && x)','(void*)!(1 || x)','(void*)((0 && x) + 0)','(void*)-(0 && x)','(void*)(long)(0 && x)','(void*)(1 ? 0 : x)','(void*)(0 ? x : 0)','(void*)(0 && 1)','(void*)(1 && 0)','(void*)(0 && 1 && x)','(void*)(0 && x && 1)','(void*)((0 && x) && 1)','(void*)(1 && (0 && x))','(void*)(1 ? 0 : 5)','(void*)((0 && x) ? 5 : 0)','(void*)(0 || 0)','(void*)(0 || (0 && x))',
 '(const void*)0','(void*)(void*)0','(void*)(int*)0','(1 ? (void*)0 : (void*)0)','(0 ? ip : (void*)0)','(x ? (void*)0 : (void*)0)','(void*)(int)0.0','(void*)(int)(0.5 - 0.25)','(void*)(sizeof(int) - 4)',"(void*)'\\0'",'(void*)(x, 0)','(void*)(0 ? 1 : 0)','(void*)((int*)0 && 1)','(void*)(1L - 1)','(void*)(unsigned char)256','vp','0','(void*)(E0)','(void*)(0 * 5)','(void*)((0 && x) * 5)','(void*)(1 == 2)','(void*)((0 && x) == 1)']
P=['ip','lp','cp','sp','rp']
print('#include <stdio.h>\nenum { E0 };struct S { int a[5]; }; int main(int argc, char** argv) { int x = argc; int c = argc > 0; int ints[4]; int* ip = ints; long* lp = (long*)ints; const char* cp = (char*)ints; struct S* sp = (struct S*)ints; int (*rp)[3] = (void*)ints; void* vp = ints; (void)vp;\n#define STEP(e) (int)((char*)((e) + 1) - (char*)(e))')
n=0
for z in Z:
    for p in P:
        for cond in ('c','1','0','c == 0'):
            for a,b in ((p,z),(z,p)):
                print(f'printf("%d %d\\n", {n}, STEP({cond} ? {a} : {b}));  // {cond} ? {a} : {b}'); n+=1
print('return 0; }')
