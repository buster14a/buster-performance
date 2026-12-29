#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to 1..20"
#endif

#if BUSTER_CASE == 1
// Omitted ternary operand `a ?: b` evaluates `a` once.
static int g_calls;
static int probe(int value)
{
    g_calls += 1;
    return value;
}
int main(void)
{
    g_calls = 0;
    int first = probe(5) ?: probe(9);
    int first_calls = g_calls;
    g_calls = 0;
    int second = probe(0) ?: probe(9);
    return !(first == 5 && first_calls == 1 && second == 9 && g_calls == 2);
}

#elif BUSTER_CASE == 2
// Statement expression yields its last expression and runs effects once.
int main(void)
{
    int side = 0;
    int value = ({ int temp = side + 2; side += 3; temp * 4; });
    int last = ({ side += 1; side; });
    return !(value == 8 && side == 4 && last == 4);
}

#elif BUSTER_CASE == 3
// `__typeof__` names a type without evaluating its expression.
int main(void)
{
    int source = 7;
    __typeof__(source) value = 4;
    __typeof__(int *) pointer = &value;
    __typeof__(source + 1L) wide = 9;
    __typeof__(source++) alias = 5;
    return !(*pointer == 4 && alias == 5 && sizeof(value) == sizeof(int) && sizeof(wide) == sizeof(long) && source == 7);
}

#elif BUSTER_CASE == 4
// `__auto_type` deduces the initializer's type.
int main(void)
{
    int source = 8;
    __auto_type number = source + 1L;
    __auto_type pointer = &source;
    __auto_type byte = (unsigned char)200;
    return !(sizeof(number) == sizeof(long) && number == 9 && *pointer == 8 && sizeof(byte) == 1 && byte == 200);
}

#elif BUSTER_CASE == 5
// Local labels `__label__` and computed goto stay in one function.
static int dispatch(int selector)
{
    return ({
        __label__ zero, one, done;
        int result;
        void *targets[2] = { &&zero, &&one };
        goto *targets[selector & 1];
    zero:
        result = 11;
        goto done;
    one:
        result = 22;
        goto done;
    done:
        result;
    });
}
int main(void)
{
    return !(dispatch(0) == 11 && dispatch(1) == 22 && dispatch(2) == 11);
}

#elif BUSTER_CASE == 6
// GNU `case low ... high:` matches every integer in the range.
static int classify(int value)
{
    int result;
    switch (value)
    {
    case 1 ... 3:
        result = 10;
        break;
    case 5 ... 7:
        result = 20;
        break;
    default:
        result = 30;
        break;
    }
    return result;
}
int main(void)
{
    return !(classify(0) == 30 && classify(1) == 10 && classify(3) == 10 && classify(5) == 20 && classify(8) == 30);
}

#elif BUSTER_CASE == 7
// GNU `[low ... high] = value` fills an inclusive range.
int main(void)
{
    int values[5] = { [0 ... 2] = 4, [3 ... 4] = 9 };
    return !(values[0] == 4 && values[1] == 4 && values[2] == 4 && values[3] == 9 && values[4] == 9 && sizeof(values) == 5 * sizeof(int));
}

#elif BUSTER_CASE == 8
// GNU unnamed struct member exposes fields in the outer struct.
struct Outer
{
    int tag;
    struct
    {
        int x;
        int y;
    };
};
int main(void)
{
    struct Outer value;
    value.tag = 1;
    value.x = 2;
    value.y = 3;
    return !(value.tag == 1 && value.x == 2 && value.y == 3);
}

#elif BUSTER_CASE == 9
// GNU empty struct has size zero; standard modes may reject it.
struct Empty
{
};
int main(void)
{
    return !(sizeof(struct Empty) == 0 && _Alignof(struct Empty) == 1);
}

#elif BUSTER_CASE == 10
// C99 flexible `tail[]` member; prefix only.
struct Flexible
{
    int count;
    int tail[];
};
int main(void)
{
    struct Flexible value = { 4 };
    return !(value.count == 4 && sizeof(struct Flexible) == sizeof(int) && __builtin_offsetof(struct Flexible, tail) == sizeof(int));
}

#elif BUSTER_CASE == 11
// GNU zero-length trailing `tail[0]` takes no space and is never accessed.
struct ZeroTail
{
    int count;
    int tail[0];
};
int main(void)
{
    struct ZeroTail value;
    value.count = 6;
    return !(value.count == 6 && sizeof(struct ZeroTail) == sizeof(int) && sizeof(value.tail) == 0 && __builtin_offsetof(struct ZeroTail, tail) == sizeof(int));
}

#elif BUSTER_CASE == 12
// GNU `aligned` and `packed` set layout.
struct __attribute__((packed)) Packed
{
    char tag;
    int value;
};
struct __attribute__((aligned(16))) Aligned
{
    char tag;
};
int main(void)
{
    struct Packed packed = { 3, 0x10203040 };
    struct Aligned aligned = { 5 };
    unsigned long address = (unsigned long)&aligned;
    return !(packed.tag == 3 && packed.value == 0x10203040 && sizeof(struct Packed) == 5 && __builtin_offsetof(struct Packed, value) == 1 && sizeof(struct Aligned) == 16 && _Alignof(struct Aligned) == 16 && address % 16 == 0);
}

#elif BUSTER_CASE == 13
// GNU union cast selects matching member.
union Number
{
    int integer;
    long wide;
};
int main(void)
{
    union Number value = (union Number)42;
    union Number late = (union Number)7L;
    return !(value.integer == 42 && late.wide == 7 && sizeof(value) == sizeof(long));
}

#elif BUSTER_CASE == 14
// Capture-free nested call, no trampoline.
static int call_nested(int input)
{
    int add_two(int value)
    {
        return value + 2;
    }
    return add_two(input);
}
int main(void)
{
    return !(call_nested(5) == 7);
}

#elif BUSTER_CASE == 15
// `__extension__` silences pedantic diagnostics only.
int main(void)
{
    int value = __extension__ ({ int temporary = 4; temporary + 3; });
    __extension__ typedef long long Wide;
    Wide wide = 5;
    return !(value == 7 && wide == 5);
}

#elif BUSTER_CASE == 16
// GNU `void *` byte arithmetic inside `bytes`.
int main(void)
{
    unsigned char bytes[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    void *base = bytes;
    void *middle = base + 3;
    void *end = middle + 4;
    return !(middle == (void *)&bytes[3] && end == (void *)&bytes[7] && *(unsigned char *)middle == 4 && *(unsigned char *)end == 8);
}

#elif BUSTER_CASE == 17
// GNU `__real__` and `__imag__` are component lvalues.
int main(void)
{
    double _Complex value = 1.5 + 2.5i;
    double real = __real__ value;
    double imaginary = __imag__ value;
    __real__ value = 4.0;
    __imag__ value += 1.0;
    double _Complex doubled = value * 2.0;
    return !(real == 1.5 && imaginary == 2.5 && __real__ value == 4.0 && __imag__ value == 3.5 && __real__ doubled == 8.0 && __imag__ doubled == 7.0);
}

#elif BUSTER_CASE == 18
// GCC variable-length structure member, separate from a C99 flexible member.
static int check(int count)
{
    struct Data
    {
        int length;
        int elements[count];
    };
    struct Data data;
    data.length = count;
    data.elements[0] = 4;
    data.elements[count - 1] = 16;
    return data.length == count && sizeof(data.elements) == sizeof(int) * (unsigned)count &&
           data.elements[0] + data.elements[count - 1] == 20;
}

int main(void)
{
    return !(check(3) && check(7));
}
#elif BUSTER_CASE == 19
// Reusing a local label name in disjoint scopes needs no indirect jump.
int main(void)
{
    int sum = 0;
    {
        __label__ here;
        goto here;
        sum = 41;
    here:
        sum += 1;
    }
    {
        __label__ here;
        goto here;
        sum = 42;
    here:
        sum += 2;
    }
    return sum != 3;
}
#elif BUSTER_CASE == 20
// Indirect branches to addresses of labels in the same function.
static int lookup(unsigned index)
{
    void *targets[] = { &&zero, &&one };
    goto *targets[index & 1u];
zero:
    return 17;
one:
    return 29;
}

int main(void)
{
    return lookup(0) != 17 || lookup(3) != 29;
}
#else
#error "define BUSTER_CASE from 1 through 20"
#endif
