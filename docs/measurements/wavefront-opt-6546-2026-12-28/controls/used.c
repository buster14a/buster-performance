static inline int probe(void) __attribute__((used));
static inline int probe(void) { return 11; }
static inline int keep(void) __attribute__((used));
static inline int keep(void) { return 5; }
int main(void) { return probe() != 11; }
