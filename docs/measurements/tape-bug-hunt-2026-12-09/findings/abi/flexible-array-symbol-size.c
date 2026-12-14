// A static object whose flexible array member is initialized: the tape object's symbol has the struct's sizeof (4)
// as its size; clang's and the full pipeline's have the object's whole size (16). A copy relocation copies st_size
// bytes, so an executable that uses the object from a shared library sees only the first 4 bytes.
// Build: see flexible-array-symbol-size.sh
struct F { int n; int fam[]; };
#ifdef LIB
struct F fam = { 3, { 11, 22, 33 } };
int after = 77;
int lib_sum(void) { return fam.fam[0] + fam.fam[1] + fam.fam[2]; }
#else
#include <stdio.h>
extern struct F fam; int lib_sum(void);
int main(void) { printf("%d %d %d %d %d\n", fam.n, fam.fam[0], fam.fam[1], fam.fam[2], lib_sum()); return 0; }
#endif
