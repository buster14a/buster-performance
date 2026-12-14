float b1(int s, float y) { return s ? y - 1.5f : 3.0f; }
double b2(int s, double y) { return s ? y - 0x1p-120 : 3.0; }
float b3(int s, float y) { return s ? y * 1.5f : 3.0f; }
float b4(int s, float y) { return s ? 1.5f - y : 3.0f; }
float b5(int s, float y) { return s ? y : y - 1.5f; }
float b6(int s, float y) { float r = s ? y - 1.5f : 3.0f; return r; }
float b7(int s, float y) { return (s ? y - 1.5f : 3.0f) + 1.0f; }
float b8(int s, float y) { return s ? y - 1.5F : 3.0f; }
long double b9(int s, long double y) { return s ? y - 1.5L : 3.0L; }
float b10(int s, float y) { return s ? y + y - 1.5f : 3.0f; }
