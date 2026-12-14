typedef unsigned long long u64;
/* Packed records, by the ABI's classes: one whose members are where their types' alignments put them keeps their
   classes; one with a member off its alignment is memory's. */
struct __attribute__((packed)) even { int a; int b; };
struct __attribute__((packed)) odd { char c; int b; };
struct late { double d; float f; } __attribute__((packed));
union __attribute__((packed)) bytes { int i; char c[5]; };

struct even sum(struct even x, int k);
struct odd tilt(struct odd x, int k);
struct late grow(struct late x, int k);
union bytes step(union bytes x, int k);
u64 sum_r(u64, int) __asm__("sum2");
void* tilt_m(void*, int, long, long, long, long, u64) __asm__("tilt2");
double grow_v(double, float, int) __asm__("grow2");
u64 step_r(u64, int) __asm__("step2");
long run(long x)
{
    struct even e = { (int)x, 2 }; e = sum(e, 10);
    struct odd o = { 3, (int)x }; o = tilt(o, 20);
    struct late l = { x + 0.5, 1.25f }; l = grow(l, 30);
    union bytes b; b.i = (int)x; b.c[4] = 7; b = step(b, 40);
    unsigned long r = (unsigned long)e.a + (unsigned long)e.b * 31 + (unsigned long)o.b * 961 + (unsigned long)o.c * 29791 + (unsigned long)(l.d * 4) * 923521 + (unsigned long)b.i * 28629151 + (unsigned long)b.c[4] * 887503681;
    r = r * 1099511628211ul + sum_r(((u64)5 << 32) | (u64)x, 7);
    struct odd made = { 0, 0 };
    void* const where = tilt_m(&made, 9, 0, 0, 0, 0, ((u64)x << 8) | 4);
    r = r * 1099511628211ul + (unsigned long)made.b + (unsigned long)made.c * 31 + (where == (void*)&made) * 961ul;
    r = r * 1099511628211ul + (unsigned long)(grow_v(x + 0.25, 2.5f, 3) * 8);
    r = r * 1099511628211ul + (step_r((u64)x | ((u64)9 << 32), 11) & 0xffffffffffull);
    return (long)r;
}
