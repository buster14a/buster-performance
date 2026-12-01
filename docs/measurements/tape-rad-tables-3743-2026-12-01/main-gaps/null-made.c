enum { K };
static const char* a = 0 * 5;
static const char* b = (1 - 1);
static const char* c = +0;
static const char* d = '\0';
static const char* e = K * 0;
long run(long v)
{
    return v + (a == b) + (c == d) + (e == a);
}
