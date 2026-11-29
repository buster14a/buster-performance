/* a comment */
#define A 1
#define ADD(x, y) ((x) + (y))
#define STR(x) #x
#define CAT(a, b) a ## b
int main(void)
{
    int x = ADD(A, 2) * 0x10 + 'a';   // line comment
    const char* s = STR(hello world) "tail\n";
    double d = 1.5e+3 + .5 + 1.f;
    unsigned long u = 0xffffffffffffffffUL;
    return CAT(x, 1) + x-- - --x;
}
