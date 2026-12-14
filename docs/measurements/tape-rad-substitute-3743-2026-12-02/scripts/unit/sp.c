#define STR(x) #x
#define XSTR(x) STR(x)
#define F2(a, b) [a b]
#define F3(a, b, c) <a b c>
#define G(a) (a)x y
#define H(a, b) a##b c d
#define K(a, b) a b##c d
#define SP(a) { a }
#define NSP(a) {a}
#define TAIL(a, b) a+b
#define E
static const char* const strings[] = {
    XSTR(F2(1, )),
    XSTR(F2(, 2)),
    XSTR(F2(,)),
    XSTR(F3(1, , 3)),
    XSTR(F3( , , )),
    XSTR(F3(1,2,3)),
    XSTR(G()),
    XSTR(G( )),
    XSTR(G(1)),
    XSTR(SP(x)),
    XSTR(NSP(x)),
    XSTR(SP( x )),
    XSTR(NSP(  x  )),
    XSTR(H(p, q)),
    XSTR(H(, q)),
    XSTR(H(p, )),
    XSTR(K(p, q)),
    XSTR(K(, )),
    XSTR(F2(E, E)),
    XSTR(F2(E 1, 2 E)),
    XSTR(TAIL(1, )),
    XSTR(TAIL(, 2)),
    XSTR(TAIL( 1 , 2 )),
};
long run(long x)
{
    unsigned long h = (unsigned long)x;
    for (unsigned i = 0; i < sizeof(strings) / sizeof(strings[0]); i += 1)
    {
        for (const char* p = strings[i]; *p != 0; p += 1)
        {
            h = h * 131u + (unsigned char)*p;
        }
        h = h * 7u + i;
    }
    return (long)(h % 1000000007u);
}
