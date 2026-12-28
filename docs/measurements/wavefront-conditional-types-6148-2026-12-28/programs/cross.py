T=['int*','unsigned*','long*','unsigned long*','long long*','char*','signed char*','unsigned char*','const int*','volatile int*','const char*','void*','const void*','volatile void*','struct S*','struct R*','const struct S*','int(*)[3]','int(*)[]','int(*)[5]','const int(*)[3]','int**','const int**','int*const*','enum E*','float*','double*','_Bool*','int(*)(int)','int(*)()','void(*)(void)','struct S(*)[2]','char*(*)[5]','long double*','__int128*','short*','union U*','int(*)[2][3]','int(*)[][3]','_Atomic int*','struct S**','void**','int***']
O=['int(*)[]','int(*)[][3]']
def decl(t,n):
    return t.replace('(*)','(*%s)'%n,1) if '(*)' in t else t+' '+n
print('int printf(const char*, ...);\nenum E { A = -1 }; struct S { int a, b, c; }; struct R { long x; char y; }; union U { char c[7]; };\n#define STEP(e) (int)((char*)((e) + 1) - (char*)(e))')
V=['v%d'%i for i in range(len(T))]
Z=['(void*)0','0','(const void*)0','(void*)(2 - 2)']
n=0
import sys
body=[]
for i,t in enumerate(T):
    print('static __attribute__((noinline)) void f%d(int c, int d%s) {'%(i,''.join(', '+decl(u,v) for u,v in zip(T,V))))
    for j,u in enumerate(T):
        if t in O and u in O: continue
        print('  printf("%%d %%d  %s | %s\\n", STEP(c ? %s : %s), STEP(d ? %s : %s));'%(t,u,V[i],V[j],V[i],V[j]))
    for z in Z:
        if t in O and z!=Z[2]: continue
        print('  printf("%%d %%d  %s | %s\\n", STEP(c ? %s : %s), STEP(d ? %s : %s));'%(t,z,V[i],z,V[i],z))
        print('  printf("%%d %%d  %s | %s\\n", STEP(c ? %s : %s), STEP(d ? %s : %s));'%(z,t,z,V[i],z,V[i]))
    print('}')
print('int main(int argc, char** argv) { long b[64]; int c = argc > 0; void* p = b;')
for i in range(len(T)): print('  f%d(c, !c%s);'%(i,', p'*len(T)))
print('return 0; }')
