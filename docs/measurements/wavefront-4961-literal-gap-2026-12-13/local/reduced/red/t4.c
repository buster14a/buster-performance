float c1(void) { return 0x1p-120f; }
float c2(void) { return 0x1p-3f; }
double c3(void) { return 0x1p-3; }
float c4(void) { return 0x1p-120f*0x1p-120f; }
float c5(void) { return 2 - 0x1p-120f; }
float c6(void) { return 0x1p3f; }
float c7(void) { return 0x1.8p+1f; }
float c8(void) { return 1e-3f; }
float c9(void) { return 0x1p+3f; }
float c10(void) { return 1e-3f*2; }
float c11(int s) { return s ? 0x1p-3f : 5.0f; }
float c12(int s) { return s ? 0x1p+3f : 5.0f; }
float c13(int s) { return s ? 0x1p3f : 5.0f; }
float c14(int s) { return s ? 1e-3f : 5.0f; }
