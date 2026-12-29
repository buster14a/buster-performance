import itertools
hd='''int printf(const char *, ...);
enum { K = 1 }; struct S { char c[20]; };
static long g;
static void done(int *p) { g = g * 7 + *p; }
#define C __attribute__((cleanup(done)))
'''
loops=['for (C int i = sizeof(enum { K = 3 }); i < 7; i += sizeof(struct S { char c[2]; })) BODY','for (int i = 0; i < 2; i += sizeof(enum { K = 9 }) / 4) BODY','if (sizeof(struct S { char c[3]; }) + a) BODY','if (a) for (C int i = K; i < 3; i++) BODY else g += 5;',
 'while (g < 50 + (long)sizeof(enum { K = 4 })) BODY','do BODY while (g < 60 + (long)sizeof(enum { K = 6 }));','switch (a + sizeof(enum { K = 2 })) default: BODY']
bodies=['g += sizeof(enum { K = 5 }) + K;','{ C int v = sizeof(struct S { char c[7]; }); g += v + sizeof(struct S) + K; }','g += ({ C int v = K + sizeof(enum { K = 8 }); v + K; });','if (sizeof(struct S { char c[5]; }) == 5) { C int w = K; g += w; } else g += 3;',
 'for (C int j = 0; j < 2; j++) if (j) g += ({ C int u = j; if (sizeof(enum { K = 11 })) u += K; u; }) + K;','{ C int v = 1; if (g > 30) break2; g += v + sizeof(struct S { char c[4]; }); }','g += ({ int r; for (C int q = 0; ; q++) if (q > (int)sizeof(enum { K = 2 })) { r = q + K; break; } r; }) + K;']
n=0; calls=''
print(hd)
for (x,l),(y,b),(z,k) in itertools.product(enumerate(loops),enumerate(bodies),enumerate(('static','static inline __attribute__((always_inline))'))):
    b=b.replace('if (g > 30) break2; ','if (g > 90) return g + K; ')
    s=l.replace('BODY',b if b.startswith('{') or l.find('else')<0 else '{ '+b+' }')
    print('%s long f%d(int a) { C int first = 1; %s int y = 2; if (sizeof(struct S { char c[6]; })) y += sizeof(struct S); C int z = y + K; return g * 100 + z + sizeof(struct S); }'%(k,n,s)); calls+='g = 0; printf("%d %%ld %%ld\\n", f%d(1), g);\n'%(n,n); n+=1
print('int main(void) {\n'+calls+'return 0; }')
