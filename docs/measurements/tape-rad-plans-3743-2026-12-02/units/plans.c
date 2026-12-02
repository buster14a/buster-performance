#define NM(x) , x
#define NM2(x, y) , x, y
#define ROW(a, b) { a, b }
#define TWO(a, b) ((a) * 3 + (b))
#define SWAP(a, b) ((b) * 5 - (a))
#define TWICE(a) ((a) + (a))
#define SUMS(a, b, c) ((a) + (b) + (c) + (a))
#define LONGP(a, b) ((a) + 1 + 2 + 3 + 4 + 5 + 6 + 7 + 8 + 9 + 10 + 11 + 12 + 13 + 14 + 15 + 16 + 17 + (b) * 2)
#define NONE() 7
#define LOOSE(a) (0 + a + 0)
#define V(a, ...) ((a) + 100)
#define P15(a) ((a) + 1 + 2 + 3 + 4 + 5 + 6 + (a))
#define P16(a) ((a) + 1 + 2 + 3 + 4 + 5 + 6 + -(a))
#define P17(a) ((a) + 1 + 2 + 3 + 4 + 5 + 6 + 7 + (a))
#define ONE 1
#define SQ(x) ((x) * (x))
#define ID(x) x
static long max2(long a, long b) { return a > b ? a : b; }
static const long T[][8] = {
  { 1 NM(2) NM(3) NM(0x4) NM(ONE) NM(SQ(2)) NM2(5, 6) },
  { 9 NM((7)) NM(8 + 1) NM(ID(10)) NM2((11), 12) NM( 13 ) NM(14) },
  ROW(15, 16), ROW((17), ONE), ROW(SQ(3), 18),
};
long run(long x)
{
    long s = 0;
    for (int i = 0; i < 2; i += 1)
    {
        for (int j = 0; j < 8; j += 1)
        {
            s = s * 3 + T[i][j];
        }
    }
    s += T[2][0] + T[2][1] * 7 + T[3][0] * 11 + T[3][1] * 13 + T[4][0] * 17 + T[4][1];
    s = s * 7 + TWO(x, 1) + TWO(max2(x, 2), (3)) + SWAP(x, 9) + SWAP(1, x) + TWICE(x + 1) + TWICE((x));
    s = s * 7 + SUMS(1, 2, 3) + SUMS(x, x + 1, x + 2);
    s = s * 7 + LONGP(x, 3) + LONGP(1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1, x);
    s = s * 7 + NONE() + LOOSE() + LOOSE(x) + LOOSE(+ 4);
    s = s * 7 + TWO(1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1, 2) + SWAP(1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1, ID(x));
    s = s * 7 + V(x) + V(x, 1) + V(2, x, x + 1, ONE);
    s = s * 7 + 1 + 2 + 3 + 4 + 5 + 6 + 7 + 8 + 9 + 10 + 11 + 12 + 13 + 14 + 15 + 16 + 17 + 18 + 19 + 20 + TWO(x, x);
    s = s * 7 + P15(x) + P16(x) + P17(x) + TWICE(1 + 1 + 1 + 1 + 1 + 1 + 1 + 1) + TWICE(1 + 1 + 1 + 1 + 1 + 1 + 1 + -1) + TWICE(1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + x);
    s = s * 7 + TWO(x, 1) + 1 + 2 + 3 + 4 + 5 + 6 + 7 + -8 + TWO(x, 2) + 1 + 2 + 3 + 4 + 5 + 6 + 7 + 8 + TWO(x, 3) - 1 - 2 - 3 - 4 - 5 - 6 - 7 + TWO(x, 4);
    return s;
}
