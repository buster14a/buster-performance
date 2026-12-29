#define RAW(...) #__VA_ARGS__
#define SHOW(...) RAW(__VA_ARGS__)
#define F(x, ...) x, ##__VA_ARGS__
#define V(...) 1, ##__VA_ARGS__
#if BUSTER_CASE >= 8 && BUSTER_CASE <= 12
#define N(x, rest...) x, ##rest
#define M(rest...) 1, ##rest
#endif
#define EMPTY
#define NINE 9
#define PLAIN(x, ...) x, __VA_ARGS__
#define TWICE(...) V(__VA_ARGS__), V(__VA_ARGS__)
#if BUSTER_CASE == 1
#define TEXT F(1)
#elif BUSTER_CASE == 2
#define TEXT F(1,)
#elif BUSTER_CASE == 3
#define TEXT F(1, EMPTY)
#elif BUSTER_CASE == 4
#define TEXT F(1, NINE)
#elif BUSTER_CASE == 5
#define TEXT V()
#elif BUSTER_CASE == 6
#define TEXT V(EMPTY)
#elif BUSTER_CASE == 7
#define TEXT V(NINE)
#elif BUSTER_CASE == 8
#define TEXT M()
#elif BUSTER_CASE == 9
#define TEXT N(1)
#elif BUSTER_CASE == 10
#define TEXT N(1,)
#elif BUSTER_CASE == 11
#define TEXT N(1, EMPTY)
#elif BUSTER_CASE == 12
#define TEXT N(1, NINE)
#elif BUSTER_CASE == 13
#define TEXT PLAIN(1,)
#elif BUSTER_CASE == 14
#define TEXT PLAIN(1, EMPTY)
#elif BUSTER_CASE == 15
#define TEXT TWICE()
#elif BUSTER_CASE == 16
#define TEXT TWICE(NINE)
#else
#error case
#endif
char value[] = "[" SHOW(TEXT) "]";
