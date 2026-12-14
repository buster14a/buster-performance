#define __DEFAULT_FN_ATTRS __attribute__((constructor))
static inline __DEFAULT_FN_ATTRS void _review_init(void) { seen = 7; }
