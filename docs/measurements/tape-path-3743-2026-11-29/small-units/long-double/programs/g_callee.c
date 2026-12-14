typedef unsigned long long u64;
/* Packed records, by the ABI's classes: one whose members are where their types' alignments put them keeps their
   classes; one with a member off its alignment is memory's. */
struct __attribute__((packed)) even { int a; int b; };
struct __attribute__((packed)) odd { char c; int b; };
struct late { double d; float f; } __attribute__((packed));
union __attribute__((packed)) bytes { int i; char c[5]; };
struct even sum(struct even x, int k) { x.a += x.b + k; return x; }
struct odd tilt(struct odd x, int k) { x.b += x.c + k; return x; }
struct late grow(struct late x, int k) { x.d += x.f + k; return x; }
union bytes step(union bytes x, int k) { x.i += k; return x; }

struct even sum2(struct even x, int k) { return sum(x, k); }
struct odd tilt2(struct odd x, int k) { return tilt(x, k); }
struct late grow2(struct late x, int k) { return grow(x, k); }
union bytes step2(union bytes x, int k) { return step(x, k); }
