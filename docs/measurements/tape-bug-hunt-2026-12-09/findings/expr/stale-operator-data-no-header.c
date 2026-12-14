#ifndef _BITS_TYPES_H
#if defined __x86_64__ && !defined __ILP32__
# define __WORDSIZE 64
#endif
#define __U32_TYPE unsigned int
#if __WORDSIZE == 32
#elif __WORDSIZE == 64
# define __UQUAD_TYPE unsigned long int
# define __STD_TYPE typedef
#endif
#ifndef _BITS_TYPESIZES_H
#if defined __x86_64__ && defined __ILP32__
#endif
#define __DEV_T_TYPE __UQUAD_TYPE
#define __UID_T_TYPE __U32_TYPE
#define __GID_T_TYPE __U32_TYPE
#ifdef __x86_64__
#endif
#endif
__STD_TYPE __DEV_T_TYPE __dev_t;
__STD_TYPE __UID_T_TYPE __uid_t;
__STD_TYPE __GID_T_TYPE __gid_t;
#endif
int f(int x) { return x && 5; }
