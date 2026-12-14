typedef float V4 __attribute__((vector_size(16)));
int main(void) { V4 local = { 1, 2, 3, 4 }; volatile V4 *p = &local; return (int)(*p)[2] - 3; }
