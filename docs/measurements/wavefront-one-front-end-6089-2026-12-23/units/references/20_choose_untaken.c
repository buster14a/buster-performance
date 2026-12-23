static inline int dead(void) { _Static_assert(0, "reached"); return 1; }
int live(void) { return __builtin_choose_expr(1, 2, dead()); }
