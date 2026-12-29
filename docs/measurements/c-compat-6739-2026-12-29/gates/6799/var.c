/* One definition under test per translation. */
#define RAW(...) #__VA_ARGS__
#define SHOW(...) RAW(__VA_ARGS__)
#if BUSTER_CASE == 1
#define M(x, ...) x, __VA_ARGS__
#define TEXT M(1)
#elif BUSTER_CASE == 2
#define M(x, ...) x, __VA_ARGS__
#define TEXT M(1,)
#elif BUSTER_CASE == 3
#define M(x, ...) x, ##__VA_ARGS__
#define TEXT M(1)
#elif BUSTER_CASE == 4
#define M(x, ...) x, ##__VA_ARGS__
#define TEXT M(1,)
#elif BUSTER_CASE == 5
#define M(x, ...) x, ##__VA_ARGS__
#define TEXT M(1,2)
#elif BUSTER_CASE == 6
#define M(x, args...) x, args
#define TEXT M(1,2)
#elif BUSTER_CASE == 7
#define M(...) x, ##__VA_ARGS__
#define TEXT M()
#elif BUSTER_CASE == 8
#define M(...) x, ##__VA_ARGS__
#define TEXT M(2)
#else
#error case
#endif
char value[] = "[" SHOW(TEXT) "]";
