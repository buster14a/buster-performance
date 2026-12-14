#define EMPTY
#define H(a) a ## x
#define G(a) H(a)
#define OBJ G(EMPTY N)
#define FN(p) G(EMPTY N) + G(M) + G(p)
int v0 = OBJ;
int v1 = OBJ;
int v2 = FN(k);
int v3 = FN(k);
#define N q
int v4 = OBJ;
int v5 = FN(k);
#define M r
int v6 = FN(k);
#define k s
int v7 = FN(k);
#undef N
int v8 = FN(k) + OBJ;
int tail_stale_run;
