struct __attribute__((warn_unused_result)) N { int a; };
enum __attribute__((warn_unused_result)) M { M0 };
struct N g(void);
enum M h(void);
void f(void)
{
    g();
    h();
}
