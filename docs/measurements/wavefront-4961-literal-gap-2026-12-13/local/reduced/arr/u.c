__int128 s1(void) { __int128 a[4] = { 1, 2, 3, 4 }; return a[2]; }
__int128 s2(int i) { __int128 a[4] = { 1, 2, 3, 4 }; return a[i]; }
__int128 s3(void) { __int128 a[4] = { 1, 2, 3, 4 }; return a[3]; }
__int128 s4(int i) { __int128 a[4]; a[0] = 1; a[1] = 2; a[2] = 3; a[3] = 4; return a[i]; }
long s5(int i) { long a[4] = { 1, 2, 3, 4 }; return a[i]; }
