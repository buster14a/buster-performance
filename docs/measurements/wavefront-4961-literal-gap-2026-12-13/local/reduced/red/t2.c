float a1(int s) { return s ? 2.0f - 0x1p-120f : 3.0f; }
int   a2(int s) { return s ? 2 - 1 : 3; }
float a3(int s, float y) { return s ? y - 0x1p-120f : 3.0f; }
float a4(int s, float y) { return s ? 2 - y : 3.0f; }
float a5(int s) { return s ? (2 - 0x1p-120f) : 3.0f; }
float a6(int s) { return s ? 2 + 0x1p-120f : 3.0f; }
double a7(int s) { return s ? 2 - 0.5 : 3.0; }
float a8(void) { return 0x1p-120f*0x1p-120f; }
float a9(void) { return 2 - 0x1p-120f; }
float a10(int s, int i) { return s ? i - 0x1p-120f : 3.0f; }
