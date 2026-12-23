static inline int dead(void) { _Static_assert(0, "reached"); return 1; }
int live(void) { return _Generic(0, int: dead(), default: 1); }
