/* --no-tape: "internal compiler error: the lowered function breaks a rule of Tier 0's (a binary operation's
   operands)"; the tape path keeps the unit (and miscompiles the store for values past int, see finding 5). */
struct B { int m : 9; } b;
__int128 w;
void f(void) { b.m %= w; }
void g(void) { b.m /= w; }
