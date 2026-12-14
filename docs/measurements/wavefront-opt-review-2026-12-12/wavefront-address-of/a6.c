// Two reads of a volatile object: both must be loads. It passes today because nothing forwards a load at -O0; the
// engine drops the qualifier while parsing, so an optimizing path would have nothing to stop it.
volatile int flag = 2;
int f(void)
{
    int a = flag;
    int b = flag;
    return a + b - 2;
}
int main(void) { return f(); }
