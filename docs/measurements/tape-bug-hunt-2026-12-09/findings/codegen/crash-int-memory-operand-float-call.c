/* compiler-release -c x.c: SIGSEGV in tape_object_reloc <- tape_x_global <- tape_cc_convert_float */
double sin(double);
double f(double d, int *n) { return *n * sin(d); }
