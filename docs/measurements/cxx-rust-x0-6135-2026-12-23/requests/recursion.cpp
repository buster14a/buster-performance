// buster#6135, X0.3: a constexpr function that calls itself is no cycle of requests. Its meaning is worked out once; an evaluation
// runs it with frames of its own. facts.sh's graph of this file has 16 constants and simulate.py finds no circular request.
constexpr int sum(int n) { return n == 0 ? 0 : n + sum(n - 1); }
constexpr bool odd(int n);
constexpr bool even(int n) { return n == 0 ? true : odd(n - 1); }
constexpr bool odd(int n) { return n == 0 ? false : even(n - 1); }
template <int N> constexpr int fib() { if constexpr (N < 2) { return N; } else { return fib<N - 1>() + fib<N - 2>(); } }
constexpr int half(int n) { int table[sum(3)] = {}; return n > 1 ? half(n / 2) + table[0] + 1 : 0; }
static_assert(sum(5) == 15);
static_assert(sum(9) == 45);
static_assert(even(10) && !even(7));
static_assert(fib<10>() == 55);
int array[sum(4)];
int main() { constexpr int a = half(64); return a + array[0] - 6; }
