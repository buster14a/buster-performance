#ifndef BUSTER_CASE
#error "Define BUSTER_CASE"
#endif

#if BUSTER_CASE == 1
#define STRING_IMPL(...) #__VA_ARGS__
#define STRING(...) STRING_IMPL(__VA_ARGS__)
#define JOIN(head, ...) head, ##__VA_ARGS__
_Static_assert(sizeof(STRING(JOIN(7, 8, 9))) == sizeof("7, 8, 9"), "retained space");
#endif

#if BUSTER_CASE == 2
_Static_assert(sizeof(__TIMESTAMP__) == 25, "24 byte timestamp plus terminator");
#endif

#if BUSTER_CASE == 3
_Static_assert(__INCLUDE_LEVEL__ == 0, "primary file");
#endif

#if BUSTER_CASE == 4
_Static_assert(sizeof(__FILE_NAME__) == sizeof("pp_small.c"), "basename");
#endif

#if BUSTER_CASE == 5
#if !defined(__is_identifier)
#error "no __is_identifier"
#elif !__is_identifier(ordinary) || __is_identifier(int)
#error "expected an identifier and a keyword"
#endif
#endif

int main(void)
{
    return 0;
}
