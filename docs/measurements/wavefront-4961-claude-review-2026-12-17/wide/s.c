struct A1 { char a[0x7fffffffu]; int x; };
struct A2 { char a[0x80000000u]; int x; };
struct A3 { int a[0x20000000u]; int x; };
struct A4 { char a[0x100000000ull]; int x; };
struct A5 { char a[0xffffffffu]; int x; };
struct A6 { char a[0x40000000u]; char b[0x40000000u]; int x; };
unsigned long s01(void) { return sizeof(struct A1); }
unsigned long s02(void) { return sizeof(struct A2); }
unsigned long s03(void) { return sizeof(struct A3); }
unsigned long s04(void) { return sizeof(struct A4); }
unsigned long s05(void) { return sizeof(struct A5); }
unsigned long s06(void) { return sizeof(struct A6); }
unsigned long o01(void) { return __builtin_offsetof(struct A1, x); }
unsigned long o02(void) { return __builtin_offsetof(struct A2, x); }
unsigned long o06(void) { return __builtin_offsetof(struct A6, x); }
unsigned long c01(void) { return sizeof(char[0x7fffffffu]); }
unsigned long c02(void) { return sizeof(char[0x80000000u]); }
unsigned long c03(void) { return sizeof(int[0x20000000u]); }
unsigned long c04(void) { return sizeof(char[0x100000000ull]); }
unsigned long c05(void) { return sizeof(int[0x40000000u]); }
unsigned long c06(void) { return sizeof(char[0x40000000u][4]); }
