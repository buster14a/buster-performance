#include <stdio.h>
#include <math.h>
double cabs(double _Complex);
float cabsf(float _Complex);
long double cabsl(long double _Complex);
double _Complex cacos(double _Complex);
float _Complex cacosf(float _Complex);
double _Complex cacosh(double _Complex);
float _Complex cacoshf(float _Complex);
long double _Complex cacoshl(long double _Complex);
long double _Complex cacosl(long double _Complex);
double carg(double _Complex);
float cargf(float _Complex);
long double cargl(long double _Complex);
double _Complex casin(double _Complex);
float _Complex casinf(float _Complex);
double _Complex casinh(double _Complex);
float _Complex casinhf(float _Complex);
long double _Complex casinhl(long double _Complex);
long double _Complex casinl(long double _Complex);
double _Complex catan(double _Complex);
float _Complex catanf(float _Complex);
double _Complex catanh(double _Complex);
float _Complex catanhf(float _Complex);
long double _Complex catanhl(long double _Complex);
long double _Complex catanl(long double _Complex);
double _Complex ccos(double _Complex);
float _Complex ccosf(float _Complex);
double _Complex ccosh(double _Complex);
float _Complex ccoshf(float _Complex);
long double _Complex ccoshl(long double _Complex);
long double _Complex ccosl(long double _Complex);
double _Complex cexp(double _Complex);
float _Complex cexpf(float _Complex);
long double _Complex cexpl(long double _Complex);
double cimag(double _Complex);
float cimagf(float _Complex);
long double cimagl(long double _Complex);
double _Complex clog(double _Complex);
float _Complex clogf(float _Complex);
long double _Complex clogl(long double _Complex);
double _Complex conj(double _Complex);
float _Complex conjf(float _Complex);
long double _Complex conjl(long double _Complex);
double _Complex cpow(double _Complex, double _Complex);
float _Complex cpowf(float _Complex, float _Complex);
long double _Complex cpowl(long double _Complex, long double _Complex);
double _Complex cproj(double _Complex);
float _Complex cprojf(float _Complex);
long double _Complex cprojl(long double _Complex);
double creal(double _Complex);
double _Complex crealf(double _Complex);
long double creall(long double _Complex);
double _Complex csin(double _Complex);
float _Complex csinf(float _Complex);
double _Complex csinh(double _Complex);
float _Complex csinhf(float _Complex);
long double _Complex csinhl(long double _Complex);
long double _Complex csinl(long double _Complex);
double _Complex csqrt(double _Complex);
float _Complex csqrtf(float _Complex);
long double _Complex csqrtl(long double _Complex);
double _Complex ctan(double _Complex);
float _Complex ctanf(float _Complex);
double _Complex ctanh(double _Complex);
float _Complex ctanhf(float _Complex);
long double _Complex ctanhl(long double _Complex);
long double _Complex ctanl(long double _Complex);
static const long double V[] = {0.5, -1.25, 3.0, 0.0, -0.0, 1e300, -2e-310, INFINITY, -INFINITY, NAN};
#define NV ((int)(sizeof(V)/sizeof(V[0])))
int main(void) {
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.p[0] = cabs(a.z); r.p[1] = 0;
    printf("cabs %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.p[0] = cabsf(a.z); r.p[1] = 0;
    printf("cabsf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.p[0] = cabsl(a.z); r.p[1] = 0;
    printf("cabsl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cacos(a.z);
    printf("cacos %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cacosf(a.z);
    printf("cacosf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cacosh(a.z);
    printf("cacosh %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cacoshf(a.z);
    printf("cacoshf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cacoshl(a.z);
    printf("cacoshl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cacosl(a.z);
    printf("cacosl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.p[0] = carg(a.z); r.p[1] = 0;
    printf("carg %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.p[0] = cargf(a.z); r.p[1] = 0;
    printf("cargf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.p[0] = cargl(a.z); r.p[1] = 0;
    printf("cargl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = casin(a.z);
    printf("casin %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = casinf(a.z);
    printf("casinf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = casinh(a.z);
    printf("casinh %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = casinhf(a.z);
    printf("casinhf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = casinhl(a.z);
    printf("casinhl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = casinl(a.z);
    printf("casinl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = catan(a.z);
    printf("catan %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = catanf(a.z);
    printf("catanf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = catanh(a.z);
    printf("catanh %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = catanhf(a.z);
    printf("catanhf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = catanhl(a.z);
    printf("catanhl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = catanl(a.z);
    printf("catanl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = ccos(a.z);
    printf("ccos %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = ccosf(a.z);
    printf("ccosf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = ccosh(a.z);
    printf("ccosh %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = ccoshf(a.z);
    printf("ccoshf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = ccoshl(a.z);
    printf("ccoshl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = ccosl(a.z);
    printf("ccosl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cexp(a.z);
    printf("cexp %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cexpf(a.z);
    printf("cexpf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cexpl(a.z);
    printf("cexpl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.p[0] = cimag(a.z); r.p[1] = 0;
    printf("cimag %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.p[0] = cimagf(a.z); r.p[1] = 0;
    printf("cimagf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.p[0] = cimagl(a.z); r.p[1] = 0;
    printf("cimagl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = clog(a.z);
    printf("clog %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = clogf(a.z);
    printf("clogf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = clogl(a.z);
    printf("clogl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = conj(a.z);
    printf("conj %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = conjf(a.z);
    printf("conjf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = conjl(a.z);
    printf("conjl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cpow(a.z, b.z);
    printf("cpow %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cpowf(a.z, b.z);
    printf("cpowf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cpowl(a.z, b.z);
    printf("cpowl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cproj(a.z);
    printf("cproj %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cprojf(a.z);
    printf("cprojf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = cprojl(a.z);
    printf("cprojl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.p[0] = creal(a.z); r.p[1] = 0;
    printf("creal %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = crealf(a.z);
    printf("crealf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.p[0] = creall(a.z); r.p[1] = 0;
    printf("creall %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = csin(a.z);
    printf("csin %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = csinf(a.z);
    printf("csinf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = csinh(a.z);
    printf("csinh %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = csinhf(a.z);
    printf("csinhf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = csinhl(a.z);
    printf("csinhl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = csinl(a.z);
    printf("csinl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = csqrt(a.z);
    printf("csqrt %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = csqrtf(a.z);
    printf("csqrtf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = csqrtl(a.z);
    printf("csqrtl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = ctan(a.z);
    printf("ctan %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = ctanf(a.z);
    printf("ctanf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { double _Complex z; double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = ctanh(a.z);
    printf("ctanh %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { float _Complex z; float p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = ctanhf(a.z);
    printf("ctanhf %d %d %a %a\n", i, j, (double)r.p[0], (double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = ctanhl(a.z);
    printf("ctanhl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  for (int i = 0; i < NV; i++) for (int j = 0; j < NV; j++) {
    union { long double _Complex z; long double p[2]; } a, b, r; a.p[0] = V[i]; a.p[1] = V[j]; b.p[0] = V[j]; b.p[1] = V[(i+3)%NV];
    r.z = ctanl(a.z);
    printf("ctanl %d %d %La %La\n", i, j, (long double)r.p[0], (long double)r.p[1]);
  }
  return 0;
}
