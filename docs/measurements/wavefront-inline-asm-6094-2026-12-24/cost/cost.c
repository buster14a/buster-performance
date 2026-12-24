// What a caller pays for a callee that keeps -O0's code (buster#6094). The inline functions are those of musl (the revision in buster's wavefront corpus), arch/x86_64
// (syscall_arch.h, pthread_arch.h, atomic_arch.h): Copyright (c) 2005-2020 Rich Felker, et al., MIT license.
typedef unsigned long uintptr_t;
static __inline long __syscall0(long n) { unsigned long ret; __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n) : "rcx", "r11", "memory"); return ret; }
static __inline long __syscall3(long n, long a1, long a2, long a3) { unsigned long ret; __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3) : "rcx", "r11", "memory"); return ret; }
static __inline long __syscall6(long n, long a1, long a2, long a3, long a4, long a5, long a6) { unsigned long ret; register long r10 __asm__("r10") = a4; register long r8 __asm__("r8") = a5; register long r9 __asm__("r9") = a6; __asm__ __volatile__ ("syscall" : "=a"(ret) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory"); return ret; }
static inline uintptr_t __get_tp() { uintptr_t tp; __asm__ ("mov %%fs:0,%0" : "=r" (tp) ); return tp; }
static inline int a_cas(volatile int *p, int t, int s) { __asm__ __volatile__ ("lock ; cmpxchg %3, %1" : "=a"(t), "=m"(*p) : "a"(t), "r"(s) : "memory" ); return t; }
static inline int a_swap(volatile int *p, int v) { __asm__ __volatile__( "xchg %0, %1" : "=r"(v), "=m"(*p) : "0"(v) : "memory" ); return v; }
long l_syscall0(long n) { long s = 0; for (long i = 0; i < n; i++) s += __syscall0(110); return s; }
long l_syscall3(long n) { long s = 0; for (long i = 0; i < n; i++) s += __syscall3(110, i, s, n); return s; }
long l_syscall6(long n) { long s = 0; for (long i = 0; i < n; i++) s += __syscall6(110, i, s, n, i, s, n); return s; }
long l_get_tp(long n) { long s = 0; for (long i = 0; i < n; i++) s += *(int *)(__get_tp() + 16); return s; }
static volatile int lock;
long l_lock(long n) { long s = 0; for (long i = 0; i < n; i++) { if (!a_cas(&lock, 0, 1)) s += 1; a_swap(&lock, 0); } return s; }
