static inline int dead(void) { _Static_assert(0,"dead"); return 0; }
int live(void) { if (0) return dead(); return 1; }
