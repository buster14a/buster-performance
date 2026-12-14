int y;
int x = (y = 1);
int a[(y = 1)];
_Static_assert((y = 1), "x");
int f(int c) { switch (c) { case (y = 1): return 1; } return 0; }
