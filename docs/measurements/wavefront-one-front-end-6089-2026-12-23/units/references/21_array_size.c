static inline int dead(void) { _Static_assert(0, "reached"); return 1; }
int live(void) { int a[dead()]; a[0] = 1; return a[0]; }
