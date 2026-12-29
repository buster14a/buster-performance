# The statement around text that is read more than once gets its record in the first reading: every header and unbraced body, by every such text.
import re
s=open('/root/t4/marks.py').read()
i=s.index('inner=['); j=s.index("hd='#define"); k=s.index("n=bad=0"); 
new='''D1='struct S { char c[9]; }'; D2='enum { K = 7 }'
texts=['sizeof(char[a + sizeof(%s)])','sizeof(char (*)[a + sizeof(%s)])','sizeof(*(char (*)[a + sizeof(%s)])0)','((char (*)[a + sizeof(%s)])0 == 0)','sizeof((char (*)[a + sizeof(%s)])0 + 1)',
 'sizeof((char[sizeof(%s)]){ 0 })','(int)sizeof(__typeof__(char[a + sizeof(%s)]))','sizeof(((char[sizeof(%s)]){ 1, 2 })[0])','_Generic((char (*)[sizeof(%s)])0, default: 5)','(int)sizeof(({ char v[a + sizeof(%s)]; v; }))',
 '__builtin_choose_expr(0, sizeof(%s), 4)','__builtin_choose_expr(1, sizeof(%s), 4)','__builtin_constant_p(sizeof(char[a + sizeof(%s)]))','(1 ? 5 : sizeof(char[a + sizeof(%s)]))','(0 && sizeof(char[a + sizeof(%s)]))','(int)_Alignof(char[sizeof(%s)])',
 '({ int s = 1; s + (int)sizeof(char[a + sizeof(%s)]); })','((int[]){ 1, sizeof(%s) })[1]','(int)sizeof(char[a + sizeof(char[a + sizeof(%s)])])','((struct { int n; char d[4]; }){ sizeof(char[a + sizeof(%s)]) }).n']
stmts=['if (T > 3) r = K + sizeof(struct S);','if (T > 3) { int y = 5; r = K + y; }','if (0) r = T; else r = K + sizeof(struct S);','if (a) r = T; else r = 2;','if (a) if (T) r = T + K;','while (T > 3 && r < 9) r += 5 + K;',
 'do r += T; while (r < 9);','do r += K; while (T > 3 && r < 9);','for (int i = T; i < 40; i += 9) r += K + sizeof(struct S);','for (int i = 0; i < T; i += 9) r += K;','for (int i = 0; i < 9; i += T) r += K + sizeof(struct S);',
 'for (int i = 0; i < 2; i++) r += T;','switch (T) default: r = K;','switch (a) case 2: r = T;','if (a) for (int i = 0; i < 2; i++) if (T) r += T; else r += K;','if (a) L: r = T;','while (a) { r = 3; break; } if (a) while (T) { r += K; break; }',
 'if (0) { r = T; } if (1) r = T;','if (a) switch (a) { case 2: r = T; }']
inner=[x.replace('T',t%d) for x in stmts for t in texts for d in (D1,D2)]
places=['int r = 0; %s ']
after=['int y = 11; int z = 13; if (sizeof(struct S { char c[4]; }) == 4) z += sizeof(struct S); int w = 17; y += K;',
 'int y = 11, z = 12, w = 13; if (a) if (sizeof(enum { K = 30 })) z += K + y; y += K;']
'''
s=s[:i]+new+s[j:]
s=s.replace("W='/tmp/mk/'","W='/tmp/mk2/'").replace('return r * 1000000','return r % 90 * 1000000')
open('/root/t4/marks2_run.py','w').write(s)
