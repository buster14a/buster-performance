// Times 16 small kernels from five compilers, in turn, and requires the same sum of results from each at the timed sizes.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
extern uint64_t forge_int_mix(uint64_t x,int64_t n);
extern uint64_t llvm_int_mix(uint64_t x,int64_t n);
extern uint64_t cl3_int_mix(uint64_t x,int64_t n);
extern uint64_t ours_int_mix(uint64_t x,int64_t n);
extern uint64_t base_int_mix(uint64_t x,int64_t n);
extern int64_t forge_fib(int64_t n);
extern int64_t llvm_fib(int64_t n);
extern int64_t cl3_fib(int64_t n);
extern int64_t ours_fib(int64_t n);
extern int64_t base_fib(int64_t n);
extern uint64_t forge_branch_walk(uint64_t x,int64_t n);
extern uint64_t llvm_branch_walk(uint64_t x,int64_t n);
extern uint64_t cl3_branch_walk(uint64_t x,int64_t n);
extern uint64_t ours_branch_walk(uint64_t x,int64_t n);
extern uint64_t base_branch_walk(uint64_t x,int64_t n);
extern int64_t forge_reg_pressure(int64_t a,int64_t b,int64_t c,int64_t d,int64_t e,int64_t f,int64_t g,int64_t h);
extern int64_t llvm_reg_pressure(int64_t a,int64_t b,int64_t c,int64_t d,int64_t e,int64_t f,int64_t g,int64_t h);
extern int64_t cl3_reg_pressure(int64_t a,int64_t b,int64_t c,int64_t d,int64_t e,int64_t f,int64_t g,int64_t h);
extern int64_t ours_reg_pressure(int64_t a,int64_t b,int64_t c,int64_t d,int64_t e,int64_t f,int64_t g,int64_t h);
extern int64_t base_reg_pressure(int64_t a,int64_t b,int64_t c,int64_t d,int64_t e,int64_t f,int64_t g,int64_t h);
extern double forge_float_poly(double x,int64_t n);
extern double llvm_float_poly(double x,int64_t n);
extern double cl3_float_poly(double x,int64_t n);
extern double ours_float_poly(double x,int64_t n);
extern double base_float_poly(double x,int64_t n);
extern int64_t forge_memory4(const int64_t* p);
extern int64_t llvm_memory4(const int64_t* p);
extern int64_t cl3_memory4(const int64_t* p);
extern int64_t ours_memory4(const int64_t* p);
extern int64_t base_memory4(const int64_t* p);
extern int64_t forge_call_chain(int64_t x);
extern int64_t llvm_call_chain(int64_t x);
extern int64_t cl3_call_chain(int64_t x);
extern int64_t ours_call_chain(int64_t x);
extern int64_t base_call_chain(int64_t x);
extern double forge_float_calls(double x);
extern double llvm_float_calls(double x);
extern double cl3_float_calls(double x);
extern double ours_float_calls(double x);
extern double base_float_calls(double x);
extern int64_t forge_memory_sum(const int64_t* p);
extern int64_t llvm_memory_sum(const int64_t* p);
extern int64_t cl3_memory_sum(const int64_t* p);
extern int64_t ours_memory_sum(const int64_t* p);
extern int64_t base_memory_sum(const int64_t* p);
extern int64_t forge_memory_update4(int64_t* p,int64_t d);
extern int64_t llvm_memory_update4(int64_t* p,int64_t d);
extern int64_t cl3_memory_update4(int64_t* p,int64_t d);
extern int64_t ours_memory_update4(int64_t* p,int64_t d);
extern int64_t base_memory_update4(int64_t* p,int64_t d);
extern int64_t forge_call_live(int64_t x);
extern int64_t llvm_call_live(int64_t x);
extern int64_t cl3_call_live(int64_t x);
extern int64_t ours_call_live(int64_t x);
extern int64_t base_call_live(int64_t x);
extern int64_t forge_multi_recurrence(int64_t n);
extern int64_t llvm_multi_recurrence(int64_t n);
extern int64_t cl3_multi_recurrence(int64_t n);
extern int64_t ours_multi_recurrence(int64_t n);
extern int64_t base_multi_recurrence(int64_t n);
extern uint64_t forge_branch_merge(uint64_t x,int64_t n);
extern uint64_t llvm_branch_merge(uint64_t x,int64_t n);
extern uint64_t cl3_branch_merge(uint64_t x,int64_t n);
extern uint64_t ours_branch_merge(uint64_t x,int64_t n);
extern uint64_t base_branch_merge(uint64_t x,int64_t n);
extern double forge_float_dot4(const double* a,const double* b);
extern double llvm_float_dot4(const double* a,const double* b);
extern double cl3_float_dot4(const double* a,const double* b);
extern double ours_float_dot4(const double* a,const double* b);
extern double base_float_dot4(const double* a,const double* b);
extern int64_t forge_store_overwrite(int64_t* p,int64_t v);
extern int64_t llvm_store_overwrite(int64_t* p,int64_t v);
extern int64_t cl3_store_overwrite(int64_t* p,int64_t v);
extern int64_t ours_store_overwrite(int64_t* p,int64_t v);
extern int64_t base_store_overwrite(int64_t* p,int64_t v);
extern int64_t forge_global_store_overwrite(int64_t* p,int64_t v);
extern int64_t llvm_global_store_overwrite(int64_t* p,int64_t v);
extern int64_t cl3_global_store_overwrite(int64_t* p,int64_t v);
extern int64_t ours_global_store_overwrite(int64_t* p,int64_t v);
extern int64_t base_global_store_overwrite(int64_t* p,int64_t v);
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec * 1e9 + (double)t.tv_nsec; }
static uint64_t bits(double d) { uint64_t u; memcpy(&u, &d, 8); return u; }
#define ONE(FN, ARGS, REPS, TO_BITS) ({ int64_t m[8] = { 1, 2, 3, 4, 5, 6, 7, 8 }; double f[8] = { 1.0, 2.0, 3.0, 4.0, 0.5, 1.5, 2.5, 3.5 }; (void)m; (void)f; \
    uint64_t s = 0; const double t0 = now(); for (int64_t r = 0; r < (REPS); r += 1) { s = s * 31 + TO_BITS(FN ARGS); } const double t = (now() - t0) / (double)(REPS); sum = s; t; })
int main(void)
{
    int bad = 0;
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_int_mix, ((uint64_t)r + 7,1000), 50000, (uint64_t)); want = sum; printf("int_mix forge %d %.3f\n", k, t);
        t = ONE(llvm_int_mix, ((uint64_t)r + 7,1000), 50000, (uint64_t)); bad += sum != want ? (printf("DIFFERS int_mix llvm\n"), 1) : 0; printf("int_mix llvm %d %.3f\n", k, t);
        t = ONE(cl3_int_mix, ((uint64_t)r + 7,1000), 50000, (uint64_t)); bad += sum != want ? (printf("DIFFERS int_mix cl3\n"), 1) : 0; printf("int_mix cl3 %d %.3f\n", k, t);
        t = ONE(ours_int_mix, ((uint64_t)r + 7,1000), 50000, (uint64_t)); bad += sum != want ? (printf("DIFFERS int_mix ours\n"), 1) : 0; printf("int_mix ours %d %.3f\n", k, t);
        t = ONE(base_int_mix, ((uint64_t)r + 7,1000), 50000, (uint64_t)); bad += sum != want ? (printf("DIFFERS int_mix base\n"), 1) : 0; printf("int_mix base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_fib, (100 + (r & 1)), 1000000, (uint64_t)); want = sum; printf("fib forge %d %.3f\n", k, t);
        t = ONE(llvm_fib, (100 + (r & 1)), 1000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS fib llvm\n"), 1) : 0; printf("fib llvm %d %.3f\n", k, t);
        t = ONE(cl3_fib, (100 + (r & 1)), 1000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS fib cl3\n"), 1) : 0; printf("fib cl3 %d %.3f\n", k, t);
        t = ONE(ours_fib, (100 + (r & 1)), 1000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS fib ours\n"), 1) : 0; printf("fib ours %d %.3f\n", k, t);
        t = ONE(base_fib, (100 + (r & 1)), 1000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS fib base\n"), 1) : 0; printf("fib base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_branch_walk, ((uint64_t)r + 17,200), 200000, (uint64_t)); want = sum; printf("branch_walk forge %d %.3f\n", k, t);
        t = ONE(llvm_branch_walk, ((uint64_t)r + 17,200), 200000, (uint64_t)); bad += sum != want ? (printf("DIFFERS branch_walk llvm\n"), 1) : 0; printf("branch_walk llvm %d %.3f\n", k, t);
        t = ONE(cl3_branch_walk, ((uint64_t)r + 17,200), 200000, (uint64_t)); bad += sum != want ? (printf("DIFFERS branch_walk cl3\n"), 1) : 0; printf("branch_walk cl3 %d %.3f\n", k, t);
        t = ONE(ours_branch_walk, ((uint64_t)r + 17,200), 200000, (uint64_t)); bad += sum != want ? (printf("DIFFERS branch_walk ours\n"), 1) : 0; printf("branch_walk ours %d %.3f\n", k, t);
        t = ONE(base_branch_walk, ((uint64_t)r + 17,200), 200000, (uint64_t)); bad += sum != want ? (printf("DIFFERS branch_walk base\n"), 1) : 0; printf("branch_walk base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_reg_pressure, (r + 1,2,3,4,5,6,7,8), 3000000, (uint64_t)); want = sum; printf("reg_pressure forge %d %.3f\n", k, t);
        t = ONE(llvm_reg_pressure, (r + 1,2,3,4,5,6,7,8), 3000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS reg_pressure llvm\n"), 1) : 0; printf("reg_pressure llvm %d %.3f\n", k, t);
        t = ONE(cl3_reg_pressure, (r + 1,2,3,4,5,6,7,8), 3000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS reg_pressure cl3\n"), 1) : 0; printf("reg_pressure cl3 %d %.3f\n", k, t);
        t = ONE(ours_reg_pressure, (r + 1,2,3,4,5,6,7,8), 3000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS reg_pressure ours\n"), 1) : 0; printf("reg_pressure ours %d %.3f\n", k, t);
        t = ONE(base_reg_pressure, (r + 1,2,3,4,5,6,7,8), 3000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS reg_pressure base\n"), 1) : 0; printf("reg_pressure base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_float_poly, (1.25 + (double)(r & 7) * 0.01,200), 200000, bits); want = sum; printf("float_poly forge %d %.3f\n", k, t);
        t = ONE(llvm_float_poly, (1.25 + (double)(r & 7) * 0.01,200), 200000, bits); bad += sum != want ? (printf("DIFFERS float_poly llvm\n"), 1) : 0; printf("float_poly llvm %d %.3f\n", k, t);
        t = ONE(cl3_float_poly, (1.25 + (double)(r & 7) * 0.01,200), 200000, bits); bad += sum != want ? (printf("DIFFERS float_poly cl3\n"), 1) : 0; printf("float_poly cl3 %d %.3f\n", k, t);
        t = ONE(ours_float_poly, (1.25 + (double)(r & 7) * 0.01,200), 200000, bits); bad += sum != want ? (printf("DIFFERS float_poly ours\n"), 1) : 0; printf("float_poly ours %d %.3f\n", k, t);
        t = ONE(base_float_poly, (1.25 + (double)(r & 7) * 0.01,200), 200000, bits); bad += sum != want ? (printf("DIFFERS float_poly base\n"), 1) : 0; printf("float_poly base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_memory4, ((m[0] = r, m)), 5000000, (uint64_t)); want = sum; printf("memory4 forge %d %.3f\n", k, t);
        t = ONE(llvm_memory4, ((m[0] = r, m)), 5000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS memory4 llvm\n"), 1) : 0; printf("memory4 llvm %d %.3f\n", k, t);
        t = ONE(cl3_memory4, ((m[0] = r, m)), 5000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS memory4 cl3\n"), 1) : 0; printf("memory4 cl3 %d %.3f\n", k, t);
        t = ONE(ours_memory4, ((m[0] = r, m)), 5000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS memory4 ours\n"), 1) : 0; printf("memory4 ours %d %.3f\n", k, t);
        t = ONE(base_memory4, ((m[0] = r, m)), 5000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS memory4 base\n"), 1) : 0; printf("memory4 base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_call_chain, (r + 1), 1500000, (uint64_t)); want = sum; printf("call_chain forge %d %.3f\n", k, t);
        t = ONE(llvm_call_chain, (r + 1), 1500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS call_chain llvm\n"), 1) : 0; printf("call_chain llvm %d %.3f\n", k, t);
        t = ONE(cl3_call_chain, (r + 1), 1500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS call_chain cl3\n"), 1) : 0; printf("call_chain cl3 %d %.3f\n", k, t);
        t = ONE(ours_call_chain, (r + 1), 1500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS call_chain ours\n"), 1) : 0; printf("call_chain ours %d %.3f\n", k, t);
        t = ONE(base_call_chain, (r + 1), 1500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS call_chain base\n"), 1) : 0; printf("call_chain base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_float_calls, (1.0 + (double)(r & 7) * 0.01), 1500000, bits); want = sum; printf("float_calls forge %d %.3f\n", k, t);
        t = ONE(llvm_float_calls, (1.0 + (double)(r & 7) * 0.01), 1500000, bits); bad += sum != want ? (printf("DIFFERS float_calls llvm\n"), 1) : 0; printf("float_calls llvm %d %.3f\n", k, t);
        t = ONE(cl3_float_calls, (1.0 + (double)(r & 7) * 0.01), 1500000, bits); bad += sum != want ? (printf("DIFFERS float_calls cl3\n"), 1) : 0; printf("float_calls cl3 %d %.3f\n", k, t);
        t = ONE(ours_float_calls, (1.0 + (double)(r & 7) * 0.01), 1500000, bits); bad += sum != want ? (printf("DIFFERS float_calls ours\n"), 1) : 0; printf("float_calls ours %d %.3f\n", k, t);
        t = ONE(base_float_calls, (1.0 + (double)(r & 7) * 0.01), 1500000, bits); bad += sum != want ? (printf("DIFFERS float_calls base\n"), 1) : 0; printf("float_calls base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_memory_sum, ((m[0] = r, m)), 1500000, (uint64_t)); want = sum; printf("memory_sum forge %d %.3f\n", k, t);
        t = ONE(llvm_memory_sum, ((m[0] = r, m)), 1500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS memory_sum llvm\n"), 1) : 0; printf("memory_sum llvm %d %.3f\n", k, t);
        t = ONE(cl3_memory_sum, ((m[0] = r, m)), 1500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS memory_sum cl3\n"), 1) : 0; printf("memory_sum cl3 %d %.3f\n", k, t);
        t = ONE(ours_memory_sum, ((m[0] = r, m)), 1500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS memory_sum ours\n"), 1) : 0; printf("memory_sum ours %d %.3f\n", k, t);
        t = ONE(base_memory_sum, ((m[0] = r, m)), 1500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS memory_sum base\n"), 1) : 0; printf("memory_sum base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_memory_update4, (m,(r & 3)), 1000000, (uint64_t)); want = sum; printf("memory_update4 forge %d %.3f\n", k, t);
        t = ONE(llvm_memory_update4, (m,(r & 3)), 1000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS memory_update4 llvm\n"), 1) : 0; printf("memory_update4 llvm %d %.3f\n", k, t);
        t = ONE(cl3_memory_update4, (m,(r & 3)), 1000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS memory_update4 cl3\n"), 1) : 0; printf("memory_update4 cl3 %d %.3f\n", k, t);
        t = ONE(ours_memory_update4, (m,(r & 3)), 1000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS memory_update4 ours\n"), 1) : 0; printf("memory_update4 ours %d %.3f\n", k, t);
        t = ONE(base_memory_update4, (m,(r & 3)), 1000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS memory_update4 base\n"), 1) : 0; printf("memory_update4 base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_call_live, (r + 1), 1500000, (uint64_t)); want = sum; printf("call_live forge %d %.3f\n", k, t);
        t = ONE(llvm_call_live, (r + 1), 1500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS call_live llvm\n"), 1) : 0; printf("call_live llvm %d %.3f\n", k, t);
        t = ONE(cl3_call_live, (r + 1), 1500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS call_live cl3\n"), 1) : 0; printf("call_live cl3 %d %.3f\n", k, t);
        t = ONE(ours_call_live, (r + 1), 1500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS call_live ours\n"), 1) : 0; printf("call_live ours %d %.3f\n", k, t);
        t = ONE(base_call_live, (r + 1), 1500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS call_live base\n"), 1) : 0; printf("call_live base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_multi_recurrence, (100 + (r & 1)), 500000, (uint64_t)); want = sum; printf("multi_recurrence forge %d %.3f\n", k, t);
        t = ONE(llvm_multi_recurrence, (100 + (r & 1)), 500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS multi_recurrence llvm\n"), 1) : 0; printf("multi_recurrence llvm %d %.3f\n", k, t);
        t = ONE(cl3_multi_recurrence, (100 + (r & 1)), 500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS multi_recurrence cl3\n"), 1) : 0; printf("multi_recurrence cl3 %d %.3f\n", k, t);
        t = ONE(ours_multi_recurrence, (100 + (r & 1)), 500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS multi_recurrence ours\n"), 1) : 0; printf("multi_recurrence ours %d %.3f\n", k, t);
        t = ONE(base_multi_recurrence, (100 + (r & 1)), 500000, (uint64_t)); bad += sum != want ? (printf("DIFFERS multi_recurrence base\n"), 1) : 0; printf("multi_recurrence base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_branch_merge, ((uint64_t)r + 17,200), 200000, (uint64_t)); want = sum; printf("branch_merge forge %d %.3f\n", k, t);
        t = ONE(llvm_branch_merge, ((uint64_t)r + 17,200), 200000, (uint64_t)); bad += sum != want ? (printf("DIFFERS branch_merge llvm\n"), 1) : 0; printf("branch_merge llvm %d %.3f\n", k, t);
        t = ONE(cl3_branch_merge, ((uint64_t)r + 17,200), 200000, (uint64_t)); bad += sum != want ? (printf("DIFFERS branch_merge cl3\n"), 1) : 0; printf("branch_merge cl3 %d %.3f\n", k, t);
        t = ONE(ours_branch_merge, ((uint64_t)r + 17,200), 200000, (uint64_t)); bad += sum != want ? (printf("DIFFERS branch_merge ours\n"), 1) : 0; printf("branch_merge ours %d %.3f\n", k, t);
        t = ONE(base_branch_merge, ((uint64_t)r + 17,200), 200000, (uint64_t)); bad += sum != want ? (printf("DIFFERS branch_merge base\n"), 1) : 0; printf("branch_merge base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_float_dot4, (f,f + 4), 2000000, bits); want = sum; printf("float_dot4 forge %d %.3f\n", k, t);
        t = ONE(llvm_float_dot4, (f,f + 4), 2000000, bits); bad += sum != want ? (printf("DIFFERS float_dot4 llvm\n"), 1) : 0; printf("float_dot4 llvm %d %.3f\n", k, t);
        t = ONE(cl3_float_dot4, (f,f + 4), 2000000, bits); bad += sum != want ? (printf("DIFFERS float_dot4 cl3\n"), 1) : 0; printf("float_dot4 cl3 %d %.3f\n", k, t);
        t = ONE(ours_float_dot4, (f,f + 4), 2000000, bits); bad += sum != want ? (printf("DIFFERS float_dot4 ours\n"), 1) : 0; printf("float_dot4 ours %d %.3f\n", k, t);
        t = ONE(base_float_dot4, (f,f + 4), 2000000, bits); bad += sum != want ? (printf("DIFFERS float_dot4 base\n"), 1) : 0; printf("float_dot4 base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_store_overwrite, (m,r), 3000000, (uint64_t)); want = sum; printf("store_overwrite forge %d %.3f\n", k, t);
        t = ONE(llvm_store_overwrite, (m,r), 3000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS store_overwrite llvm\n"), 1) : 0; printf("store_overwrite llvm %d %.3f\n", k, t);
        t = ONE(cl3_store_overwrite, (m,r), 3000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS store_overwrite cl3\n"), 1) : 0; printf("store_overwrite cl3 %d %.3f\n", k, t);
        t = ONE(ours_store_overwrite, (m,r), 3000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS store_overwrite ours\n"), 1) : 0; printf("store_overwrite ours %d %.3f\n", k, t);
        t = ONE(base_store_overwrite, (m,r), 3000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS store_overwrite base\n"), 1) : 0; printf("store_overwrite base %d %.3f\n", k, t);
    }
    for (int k = 0; k < 7; k += 1)
    {
        uint64_t sum = 0, want = 0; double t;
        t = ONE(forge_global_store_overwrite, (m,r), 3000000, (uint64_t)); want = sum; printf("global_store_overwrite forge %d %.3f\n", k, t);
        t = ONE(llvm_global_store_overwrite, (m,r), 3000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS global_store_overwrite llvm\n"), 1) : 0; printf("global_store_overwrite llvm %d %.3f\n", k, t);
        t = ONE(cl3_global_store_overwrite, (m,r), 3000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS global_store_overwrite cl3\n"), 1) : 0; printf("global_store_overwrite cl3 %d %.3f\n", k, t);
        t = ONE(ours_global_store_overwrite, (m,r), 3000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS global_store_overwrite ours\n"), 1) : 0; printf("global_store_overwrite ours %d %.3f\n", k, t);
        t = ONE(base_global_store_overwrite, (m,r), 3000000, (uint64_t)); bad += sum != want ? (printf("DIFFERS global_store_overwrite base\n"), 1) : 0; printf("global_store_overwrite base %d %.3f\n", k, t);
    }
    return bad != 0;
}
