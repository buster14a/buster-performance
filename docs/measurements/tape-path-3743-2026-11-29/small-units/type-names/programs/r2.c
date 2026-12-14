/* A compound literal of a scalar type: an object of that type, initialized as one, whose value and address are its
   own. */
static long deref(const long* p) { return *p; }
static void bump(int* p) { *p += 3; }
long run(long x)
{
    long r = (int){ (int)x } + (long){ x * 2 };
    r = r * 31 + deref(&(long){ x + 7 });
    int* p = &(int){ 5 };
    bump(p);
    r = r * 31 + *p;
    r = r * 31 + (long)(double){ x } * 2 + (long)((float){ 1.5f } * 4);
    r = r * 31 + (unsigned char){ (unsigned char)(x + 250) };
    r = r * 31 + ((_Bool){ x } + (_Bool){ 0 });
    const char* s = (const char*){ "tape" };
    r = r * 31 + s[2];
    r = r * 31 + ((int){ 1 } = (int)x);
    r = r * 31 + (long)((long double){ x } * 3);
    r = r * 31 + (enum { first = 2, second }){ second };
    for (int i = 0; i < 3; i++) r += (int){ i } * (int){ i + 1 };
    r = r * 31 + ({ int v = { (int)x }; long w = { v + 1 }; v + w; });
    return r;
}
