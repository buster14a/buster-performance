// Linux x86-64, GNU C variadic comma controls. Compile one case at a time.
#define SHOW_IMPL(...) #__VA_ARGS__
#define SHOW(...) SHOW_IMPL(__VA_ARGS__)
#define A(head, ...) head,##__VA_ARGS__
#define B(head, ...) head, ##__VA_ARGS__
#define C(head, ...) head,## __VA_ARGS__
#define D(head, ...) head, ## __VA_ARGS__
#define E(head, tail...) head, ##tail
#define BLANK
#define START 8
#if BUSTER_CASE == 1
#define VALUE A(7)
#elif BUSTER_CASE == 2
#define VALUE A(7,)
#elif BUSTER_CASE == 3
#define VALUE A(7,8)
#elif BUSTER_CASE == 4
#define VALUE A(7, 8)
#elif BUSTER_CASE == 5
#define VALUE B(7)
#elif BUSTER_CASE == 6
#define VALUE B(7, )
#elif BUSTER_CASE == 7
#define VALUE B(7,8)
#elif BUSTER_CASE == 8
#define VALUE B(7, 8)
#elif BUSTER_CASE == 9
#define VALUE C(7,8)
#elif BUSTER_CASE == 10
#define VALUE C(7, 8)
#elif BUSTER_CASE == 11
#define VALUE D(7,8)
#elif BUSTER_CASE == 12
#define VALUE D(7, 8)
#elif BUSTER_CASE == 13
#define VALUE E(7)
#elif BUSTER_CASE == 14
#define VALUE E(7,)
#elif BUSTER_CASE == 15
#define VALUE E(7,8)
#elif BUSTER_CASE == 16
#define VALUE E(7, 8)
#elif BUSTER_CASE == 17
#define VALUE B(7, BLANK)
#elif BUSTER_CASE == 18
#define VALUE B(7, START, 9)
#elif BUSTER_CASE == 19
#define VALUE B(7, 8, 9)
#elif BUSTER_CASE == 20
#define VALUE B(7,8,9)
#else
#error "define BUSTER_CASE as 1..20"
#endif
char text[] = "[" SHOW(VALUE) "]";
