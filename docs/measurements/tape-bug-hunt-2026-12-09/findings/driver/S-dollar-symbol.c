int $x = 2; static int $s = 3; int $f(int a){ return a + $x + $s; } int g(void){ return $f(1); } int *p(void){ return &$x; } int (*q(void))(int){ return $f; }
int main(void){ return g() + *p() + q()(1) - 14; }
