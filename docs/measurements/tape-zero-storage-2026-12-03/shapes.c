struct Nested { unsigned x; unsigned short y; unsigned char z[3]; };
struct Flags { unsigned a:5, b:4, c:2; };
union Bits { unsigned long u; double d; };
unsigned char g0[257] = {0};
unsigned char g1[257] = { [256] = 0 };
unsigned char g2[] = {0,0,0,0,0,0};
unsigned char g3[257] = "";
unsigned char g4[257] = "AB";
int *nil = 0;
unsigned long sentinel = 0x12345678ul;
unsigned long *link_at_zero = &sentinel;
unsigned long *const external_ref = &sentinel;
unsigned long high[8] = { [7] = 0x8000000000000000ul };
struct Nested all_nested[3] = { {.y=0}, [2]={.x=0,.z={0,0,0}} };
struct Flags flags_zero = {0};
struct Flags flags_nonzero = { .c=2 };
union Bits positive = { .d=0.0 };
union Bits negative = { .d=-0.0 };
const unsigned char readonly[32] = {0};
unsigned char named __attribute__((section(".rodata"))) = 0;
extern unsigned char prior_named __attribute__((section(".rodata")));
unsigned char prior_named = 0;
extern unsigned char g0_alias[257] __attribute__((alias("g0")));
_Thread_local unsigned tls = 0;
int tentative;
int declared; int declared = 0;
unsigned char aligned_area[31] __attribute__((aligned(4096))) = {0};
unsigned char preserved_before[5] = {1,2,3,4,5};
unsigned char middle_zero[31] __attribute__((aligned(1024))) = {0};
unsigned char preserved_after[7] = {7,6,5,4,3,2,1};

int check_shapes(unsigned i)
{
    static unsigned char local[513] = {0};
    static unsigned char local_named __attribute__((section(".rodata"))) = 0;
    if (((unsigned long)aligned_area & 4095ul) || ((unsigned long)middle_zero & 1023ul) ||
        positive.u != 0 || negative.u != 0x8000000000000000ul || g0_alias != &g0[0]) return 1;
    if (nil || link_at_zero != &sentinel || external_ref != &sentinel || *link_at_zero != 0x12345678ul ||
        flags_zero.a || flags_zero.b || flags_zero.c || flags_nonzero.c != 2 || high[7] != 0x8000000000000000ul) return 2;
    if (g4[0]!='A' || g4[1]!='B' || g4[i%255+2] || g2[i%6] || g3[i%257] || g1[i%257] || readonly[i%32] ||
        all_nested[i%3].x || all_nested[i%3].y || all_nested[i%3].z[i%3]) return 3;
    if (preserved_before[i%5] != i%5+1 || preserved_after[i%7] != 7-i%7 || g0[i%257] || local[i%513] ||
        local_named || named || prior_named || tls || declared || tentative) return 4;
    g0[i%257]=9; local[i%513]=11; tls=13; tentative=17;
    int result = g0_alias[i%257]+local[i%513]+tls+tentative;
    g0[i%257]=0; local[i%513]=0; tls=0; tentative=0;
    return result == 50 ? 0 : 5;
}
