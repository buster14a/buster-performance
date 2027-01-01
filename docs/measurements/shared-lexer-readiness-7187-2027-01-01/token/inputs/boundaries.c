#define P +
#define M -
#define N 2
#define REF *
int f(void) {
    int i = 3;
    int *q = &i;
    int a = i P+N;
    int b = i M-N;
    return a + b + (12 / REF q);
}
int (*boundary)(void) = f;
