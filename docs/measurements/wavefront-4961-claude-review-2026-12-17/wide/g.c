char big2[0x80000000u];
char big3[3000000000u];
char big4[0x100000000ull];
char small_after[16];
unsigned long sz2(void) { return sizeof big2; }
unsigned long sz3(void) { return sizeof big3; }
unsigned long sz4(void) { return sizeof big4; }
