typedef unsigned long long u64;
/* Packed records, by the ABI's classes: one whose members are where their types' alignments put them keeps their
   classes; one with a member off its alignment is memory's. */
struct __attribute__((packed)) even { int a; int b; };
struct __attribute__((packed)) odd { char c; int b; };
struct late { double d; float f; } __attribute__((packed));
union __attribute__((packed)) bytes { int i; char c[5]; };
static struct even sum(struct even x, int k) { x.a += x.b + k; return x; }
static struct odd tilt(struct odd x, int k) { x.b += x.c + k; return x; }
static struct late grow(struct late x, int k) { x.d += x.f + k; return x; }
static union bytes step(union bytes x, int k) { x.i += k; return x; }
/* The same functions called as the classes say their arguments and results travel. */
typedef u64 (*even_in_a_register)(u64, int);
typedef void* (*odd_in_memory)(void*, int, long, long, long, long, u64);
typedef double (*late_in_vector_registers)(double, float, int);
typedef u64 (*bytes_in_a_register)(u64, int);
long run(long x)
{
    struct even e = { (int)x, 2 }; e = sum(e, 10);
    struct odd o = { 3, (int)x }; o = tilt(o, 20);
    struct late l = { x + 0.5, 1.25f }; l = grow(l, 30);
    union bytes b; b.i = (int)x; b.c[4] = 7; b = step(b, 40);
    unsigned long r = (unsigned long)e.a + (unsigned long)e.b * 31 + (unsigned long)o.b * 961 + (unsigned long)o.c * 29791 + (unsigned long)(l.d * 4) * 923521 + (unsigned long)b.i * 28629151 + (unsigned long)b.c[4] * 887503681;
    r = r * 1099511628211ul + ((even_in_a_register)sum)(((u64)5 << 32) | (u64)x, 7);
    struct odd made = { 0, 0 };
    void* const where = ((odd_in_memory)tilt)(&made, 9, 0, 0, 0, 0, ((u64)x << 8) | 4);
    r = r * 1099511628211ul + (unsigned long)made.b + (unsigned long)made.c * 31 + (where == (void*)&made) * 961ul;
    r = r * 1099511628211ul + (unsigned long)(((late_in_vector_registers)grow)(x + 0.25, 2.5f, 3) * 8);
    r = r * 1099511628211ul + (((bytes_in_a_register)step)((u64)x | ((u64)9 << 32), 11) & 0xffffffffffull);
    return (long)r;
}
