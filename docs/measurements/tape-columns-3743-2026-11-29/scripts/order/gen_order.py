# gen_order.py OUT_DIR [COPIES]: the same statements in two orders, for the tape generator (preprocessed C, no
# headers). 24 statement forms, COPIES of each (500), in one function: grouped.i has each form's copies together,
# shuffled.i the same statements in a fixed pseudo-random order. order.txt names each statement's form, a line a
# statement, for each file.
import random, sys
out = sys.argv[1]; copies = int(sys.argv[2]) if len(sys.argv) > 2 else 500
head = '''struct T { int v; long w; struct T *next; };
struct S { int a; int b; long c; char d; unsigned char e; short f; struct T *t; struct S *next; char *z; };
extern int g1(struct S *);
extern int g2(struct S *, int);
extern void g3(struct S *, int, int);
extern struct S *g4(struct S *);
static int h1(struct S *p) { return p->a; }
int gv;
'''
forms = [
    ('x = 5 ;', ['x = 5;']),
    ('x = y ;', ['x = y;']),
    ('p -> a = 0 ;', ['p->a = 0;']),
    ('p -> a = x ;', ['p->a = x;']),
    ('x = p -> a ;', ['x = p->a;']),
    ('p -> c = q -> c ;', ['p->c = q->c;']),
    ('x = p -> t -> v ;', ['x = p->t->v;']),
    ('g1 ( p ) ;', ['g1(p);']),
    ('g2 ( p , x ) ;', ['g2(p, x);']),
    ('g3 ( p , x , 0 ) ;', ['g3(p, x, 0);']),
    ('x = g1 ( p ) ;', ['x = g1(p);']),
    ('x = h1 ( p ) ;', ['x = h1(p);']),
    ('q = g4 ( p ) ;', ['q = g4(p);']),
    ('if ( x == 5 ) y = 1 ;', ['if (x == 5)', 'y = 1;']),
    ('if ( p -> a ) y = 1 ;', ['if (p->a)', 'y = 1;']),
    ('if ( x ) { y = 1 ; }', ['if (x)', '{', 'y = 1;', '}']),
    ('if ( p -> a == 0 && q ) y = 2 ;', ['if (p->a == 0 && q)', 'y = 2;']),
    ('x ++ ;', ['x++;']),
    ('x += p -> b ;', ['x += p->b;']),
    ('p -> e = ( unsigned char ) x ;', ['p->e = (unsigned char)x;']),
    ('z [ x ] = 0 ;', ['z[x] = 0;']),
    ('gv = x + y * 2 ;', ['gv = x + y * 2;']),
    ('p = p -> next ;', ['p = p->next;']),
    ('x = p -> a + q -> b - 1 ;', ['x = p->a + q->b - 1;']),
]
items = [(n, i) for n in range(len(forms)) for i in range(copies)]
def write(name, order):
    with open('%s/%s.i' % (out, name), 'w') as f, open('%s/%s.order.txt' % (out, name), 'w') as o:
        f.write(head)
        f.write('int work(struct S *p, struct S *q, char *z, int x, int y)\n{\n')
        for n, i in order:
            f.write('    ' + ' '.join(forms[n][1]) + '\n')
            for part in range(len(forms[n][1])): o.write('%d %d %s\n' % (n, part, forms[n][0]))
        f.write('    return x + y;\n}\n')
write('grouped', items)
rng = random.Random(3743)
shuffled = items[:]
rng.shuffle(shuffled)
write('shuffled', shuffled)
print('%d forms, %d copies each, %d statements' % (len(forms), copies, len(items)))
