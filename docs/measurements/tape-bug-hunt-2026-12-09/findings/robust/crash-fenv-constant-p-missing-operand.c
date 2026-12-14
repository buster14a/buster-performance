#pragma STDC FENV_ACCESS ON
int f(void) { return __builtin_constant_p(1.0/); }
