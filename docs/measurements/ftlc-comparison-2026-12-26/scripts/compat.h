/* GCC's library builtins as the libc functions they stand for, for a compiler without them (buster#5565). */
void abort(void) __attribute__((noreturn)); void exit(int) __attribute__((noreturn));
void *memset(void *, int, unsigned long); void *memcpy(void *, const void *, unsigned long); void *memmove(void *, const void *, unsigned long);
int memcmp(const void *, const void *, unsigned long); int strcmp(const char *, const char *); int strncmp(const char *, const char *, unsigned long);
unsigned long strlen(const char *); char *strcpy(char *, const char *); char *strncpy(char *, const char *, unsigned long); char *strchr(const char *, int);
char *strcat(char *, const char *); char *strrchr(const char *, int); char *strstr(const char *, const char *); void *memchr(const void *, int, unsigned long);
int printf(const char *, ...); int sprintf(char *, const char *, ...); int snprintf(char *, unsigned long, const char *, ...); int puts(const char *); int putchar(int);
void *malloc(unsigned long); void *calloc(unsigned long, unsigned long); void *realloc(void *, unsigned long); void free(void *);
double fabs(double); float fabsf(float); long double fabsl(long double); int abs(int); long labs(long); long long llabs(long long);
double copysign(double, double); float copysignf(float, float); long double copysignl(long double, long double);
double sqrt(double); float sqrtf(float);
#define __builtin_abort abort
#define __builtin_exit exit
#define __builtin_memset memset
#define __builtin_memcpy memcpy
#define __builtin_memmove memmove
#define __builtin_memcmp memcmp
#define __builtin_strcmp strcmp
#define __builtin_strncmp strncmp
#define __builtin_strlen strlen
#define __builtin_strcpy strcpy
#define __builtin_strncpy strncpy
#define __builtin_strchr strchr
#define __builtin_strcat strcat
#define __builtin_strrchr strrchr
#define __builtin_strstr strstr
#define __builtin_memchr memchr
#define __builtin_printf printf
#define __builtin_sprintf sprintf
#define __builtin_snprintf snprintf
#define __builtin_puts puts
#define __builtin_putchar putchar
#define __builtin_malloc malloc
#define __builtin_calloc calloc
#define __builtin_realloc realloc
#define __builtin_free free
#define __builtin_fabs fabs
#define __builtin_fabsf fabsf
#define __builtin_fabsl fabsl
#define __builtin_abs abs
#define __builtin_labs labs
#define __builtin_llabs llabs
#define __builtin_copysign copysign
#define __builtin_copysignf copysignf
#define __builtin_copysignl copysignl
#define __builtin_sqrt sqrt
#define __builtin_sqrtf sqrtf
