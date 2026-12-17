struct T1 { char a[0x1ffffff0u]; int x; };
struct T2 { char a[0x20000000u]; int x; };
struct T3 { char a[0x30000000u]; int x; };
struct T4 { char a[0x40000000u]; int x; };
struct T5 { int x; char a[0x20000000u]; };
struct T6 { char a[0x10000000u]; char b[0x10000000u]; int x; };
unsigned long t1s(void) { return sizeof(struct T1); }
unsigned long t1o(void) { return __builtin_offsetof(struct T1, x); }
unsigned long t2s(void) { return sizeof(struct T2); }
unsigned long t2o(void) { return __builtin_offsetof(struct T2, x); }
unsigned long t3s(void) { return sizeof(struct T3); }
unsigned long t3o(void) { return __builtin_offsetof(struct T3, x); }
unsigned long t4s(void) { return sizeof(struct T4); }
unsigned long t4o(void) { return __builtin_offsetof(struct T4, x); }
unsigned long t5s(void) { return sizeof(struct T5); }
unsigned long t6s(void) { return sizeof(struct T6); }
unsigned long t6o(void) { return __builtin_offsetof(struct T6, x); }
