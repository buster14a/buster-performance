__int128 q1(int s, __int128 a, __int128 b) { return s ? a : b; }
__int128 q2(int s, __int128 a) { return s ? 5 : a; }
__int128 q3(int s, __int128 a) { return s ? a : -7; }
unsigned __int128 q4(int s, unsigned __int128 a, unsigned __int128 b) { return (s ? a : b) + 1; }
long double q5(int s, __int128 a, long double x) { return s ? a : x; }
long double q6(int s, __int128 a, long double x) { return s ? x : a; }
struct P { long a, b, c; };
struct P q7(int s, struct P x, struct P y) { return s ? x : y; }
