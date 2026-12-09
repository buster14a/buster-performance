/* A variant of finding 1 with no call in the source: the complex product is a call of __muldc3. */
double _Complex f(long *p, double _Complex z) { return *p + z * z; }
