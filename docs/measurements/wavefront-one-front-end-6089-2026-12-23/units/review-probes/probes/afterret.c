static inline int dead(void) { _Static_assert(0,"dead"); return 0; }
int live(void) { return 1; return dead(); }
