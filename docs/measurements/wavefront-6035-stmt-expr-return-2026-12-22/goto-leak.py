import subprocess
S='/tmp/claude-0/s/675215106676/scratchpad/bin/'
X=['id(1) + ({ if (i >= 0) goto next; 3; })','id(({ if (i >= 0) goto next; 3; }))','id(1) + id(({ if (i >= 0) goto next; 3; }))','id2(id(1), ({ if (i >= 0) goto next; 3; }))','id(1) + id2(id(2), ({ if (i >= 0) goto next; 3; }))','id8(1, 2, 3, 4, 5, 6, 7, ({ if (i >= 0) goto next; 3; }))','id8(1, 2, 3, 4, 5, 6, ({ if (i >= 0) goto next; 3; }), 8)','id(1) + ((P){id(2), ({ if (i >= 0) goto next; 3; })}).a','id(1) + (i ? ({ if (i >= 0) goto next; 3; }) : ({ if (i >= 0) goto next; 3; }))','({ int q = id(1) + ({ if (i >= 0) goto next; 3; }); q; })','id(1) + ({ int q = id(1) + ({ if (i >= 0) goto next; 3; }); q; })','(id(1) * 2 + id(2)) * (id(3) + ({ if (i >= 0) goto next; 3; }))','id(1) + ({ switch (i & 1) { case 0: goto next; } if (i & 1) goto next; 3; })','(int)(id(1) + ldx * ({ if (i >= 0) goto next; 3; }))','(int)gs((S){{id(1)}, ({ if (i >= 0) goto next; 3; })})','fpx(id(1), ({ if (i >= 0) goto next; 3; }))','va(id(1), 2.5, 3, 4, 5, 6, 7, 8, ({ if (i >= 0) goto next; 3; }))','arr[id(1)] + arr[({ if (i >= 0) goto next; 3; })]','(arr[id(1)] = ({ if (i >= 0) goto next; 3; }))','(arr[id(1)] += ({ if (i >= 0) goto next; 3; }))']
PRE='''extern int printf(const char*, ...); typedef struct { int a, b; } P; typedef struct { short h[7]; double d; } S; int arr[9]; long double ldx = 2;
int id(int x) { return x; } int id2(int x, int y) { return x + y; } int id8(int a, int b, int c, int d, int e, int f, int g, int h) { return a + h; } double gs(S s) { return s.d; } int (*fpx)(int, int) = id2; int va(int n, ...) { return n; }
int depth(void) { char c; static char* first; if (!first) first = &c; return (int)(first - &c); }
'''
import sys
for a in sys.argv[1:]:
    for x in X:
        open('dp.c','w').write(PRE+'int grow(int n) { int d = 0; for (int i = 0; i < n; i++) { d += %s; next: d = depth(); } return d; }\nint main(void) { printf("%%d", grow(1000)); return 0; }\n'%x)
        r=subprocess.run([S+a.split()[0]]+a.split()[1:]+['-w','-c','dp.c','-o','dp.o'],capture_output=True,text=True)
        if r.returncode: print(a,x,r.stderr[-100:]); continue
        subprocess.run(['clang','-no-pie','dp.o','-o','dp']); o=subprocess.run(['./dp'],capture_output=True,text=True)
        c=subprocess.run(['/tmp/claude-0/s/675215106676/scratchpad/objcheck','dp.o'],capture_output=True,text=True)
        print('%-8s %-100s leak %s rc %d objcheck %d'%(a[:8],x[:100],o.stdout,o.returncode,c.returncode))
