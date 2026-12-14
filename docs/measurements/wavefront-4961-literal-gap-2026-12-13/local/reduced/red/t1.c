float f1(int sign) { return sign ? 2 - 0x1p-120f : 0x1p-120f*0x1p-120f; }
float f2(int sign) { return sign ? 2.0f : 0x1p-120f*0x1p-120f; }
float f3(int sign) { return sign ? 1.5f : 2.5f; }
float f4(int sign) { return sign ? 2 - 0x1p-120f : 3.0f; }
float f5(int sign, float y) { return sign ? y : 0x1p-120f*0x1p-120f; }
int   f6(int sign) { return sign ? 2 : 3*4; }
