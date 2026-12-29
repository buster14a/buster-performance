enum { unit = sizeof(void) };
_Static_assert(unit == 1, "unit");
unsigned f(void) { return unit; }
