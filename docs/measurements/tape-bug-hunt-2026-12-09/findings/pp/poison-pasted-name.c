#pragma GCC poison zz
#define CAT(a, b) a##b
int CAT(z, z);
int main(void) { return CAT(z, z); }
