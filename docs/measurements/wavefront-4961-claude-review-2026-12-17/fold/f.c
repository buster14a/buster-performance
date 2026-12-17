static int tab[74];
struct S { long a, b, c; };
int f1(void) { return 296 / 8; }
unsigned long f2(void) { return sizeof(tab) / sizeof(tab[0]); }
int f3(void) { return (int)(sizeof(tab) / sizeof(tab[0])); }
int f4(void) { return (1 << 5) | 3; }
int f5(void) { return 100 * 3; }
unsigned long f6(void) { return sizeof(int) * 4; }
unsigned long f7(void) { return sizeof(struct S) + 8; }
int f8(int x) { return x / 8; }
unsigned f9(unsigned x) { return x / 8u; }
int f10(int x) { return x % 16; }
long f11(void) { return 296L % 7L; }
int f12(void) { return 7 - 2; }
