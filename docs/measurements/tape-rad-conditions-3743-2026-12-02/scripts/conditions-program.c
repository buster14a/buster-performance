#include <cond.h>
#define ONE 1
#define ZERO 0
#define BIG 199901L
#define HEX 0x1F
#define OCT 017
#define UNS 7u
#define LL 5LL
#define PAREN (2)
#define SUM 1 + 1
#define ALIAS ONE
#define F(x) x
#if defined ONE && defined(ZERO) && !defined UNDEF
#define C0 1
#else
#define C0 0
#endif
#if defined ( ONE )
#define C1 1
#else
#define C1 0
#endif
#if !defined ONE
#define C2 1
#else
#define C2 0
#endif
#if ONE
#define C3 1
#else
#define C3 0
#endif
#if ZERO
#define C4 1
#else
#define C4 0
#endif
#if !ONE
#define C5 1
#else
#define C5 0
#endif
#if !!ONE
#define C6 1
#else
#define C6 0
#endif
#if ! ONE
#define C7 1
#else
#define C7 0
#endif
#if UNDEF
#define C8 1
#else
#define C8 0
#endif
#if !UNDEF
#define C9 1
#else
#define C9 0
#endif
#if BIG >= 199901
#define C10 1
#else
#define C10 0
#endif
#if BIG > 199901L
#define C11 1
#else
#define C11 0
#endif
#if HEX == 31
#define C12 1
#else
#define C12 0
#endif
#if OCT == 15
#define C13 1
#else
#define C13 0
#endif
#if UNS == 7
#define C14 1
#else
#define C14 0
#endif
#if LL != 5
#define C15 1
#else
#define C15 0
#endif
#if PAREN == 2
#define C16 1
#else
#define C16 0
#endif
#if SUM == 2
#define C17 1
#else
#define C17 0
#endif
#if ALIAS
#define C18 1
#else
#define C18 0
#endif
#if F(1)
#define C19 1
#else
#define C19 0
#endif
#if 0x7fffffffffffffff > 9223372036854775806
#define C20 1
#else
#define C20 0
#endif
#if 9223372036854775807 == 0x7fffffffffffffff
#define C21 1
#else
#define C21 0
#endif
#if 1 || 0 && 0
#define C22 1
#else
#define C22 0
#endif
#if 0 && 0 || 1
#define C23 1
#else
#define C23 0
#endif
#if 0 || 0
#define C24 1
#else
#define C24 0
#endif
#if ONE < 2 && ZERO > 1
#define C25 1
#else
#define C25 0
#endif
#if ONE<=1
#define C26 1
#else
#define C26 0
#endif
#if ONE>=2
#define C27 1
#else
#define C27 0
#endif
#if ZERO<1
#define C28 1
#else
#define C28 0
#endif
#if 2>ONE
#define C29 1
#else
#define C29 0
#endif
#if 00
#define C30 1
#else
#define C30 0
#endif
#if 0x0
#define C31 1
#else
#define C31 0
#endif
#if HEX != 0x1fu
#define C32 1
#else
#define C32 0
#endif
#if OCT == 017
#define C33 1
#else
#define C33 0
#endif
#if BIG == BIG
#define C34 1
#else
#define C34 0
#endif
#if ONE == ALIAS
#define C35 1
#else
#define C35 0
#endif
#if ZERO || ONE && ZERO
#define C36 1
#else
#define C36 0
#endif
#if defined F && F(0) == 0
#define C37 1
#else
#define C37 0
#endif
#if 1 == 1 == 1
#define C38 1
#else
#define C38 0
#endif
#if 3 > 2 > 1
#define C39 1
#else
#define C39 0
#endif
#if ONE + 1 == 2
#define C40 1
#else
#define C40 0
#endif
#if SYS_ONE == 1
#define C41 1
#else
#define C41 0
#endif
#if SYS_TWO
#define C42 1
#else
#define C42 0
#endif
#if !SYS_ZERO
#define C43 1
#else
#define C43 0
#endif
#if defined SYS_LATER
#define C44 1
#else
#define C44 0
#endif
#if SYS_LATER
#define C45 1
#else
#define C45 0
#endif
#if !HEX == 1
#define C46 1
#else
#define C46 0
#endif
#if !ZERO < 2
#define C47 1
#else
#define C47 0
#endif
#if HEX >= 31
#define C48 1
#else
#define C48 0
#endif
#if HEX <= 31
#define C49 1
#else
#define C49 0
#endif
#if HEX > 31
#define C50 1
#else
#define C50 0
#endif
#if HEX < 31
#define C51 1
#else
#define C51 0
#endif
#if !!HEX > 1
#define C52 1
#else
#define C52 0
#endif
#if !!OCT == 1
#define C53 1
#else
#define C53 0
#endif
#if ZERO
#define CHAIN 1
#elif UNDEF
#define CHAIN 2
#elif defined ONE && ONE == 2
#define CHAIN 3
#elif HEX == 31 || 0
#define CHAIN 4
#else
#define CHAIN 5
#endif
long run(long v)
{
    return v + CHAIN * 1000000000000L + (long)C0 * 1 + (long)C1 * 2 + (long)C2 * 4 + (long)C3 * 8 + (long)C4 * 16 + (long)C5 * 32 + (long)C6 * 64 + (long)C7 * 128 + (long)C8 * 256 + (long)C9 * 512 + (long)C10 * 1024 + (long)C11 * 2048 + (long)C12 * 4096 + (long)C13 * 8192 + (long)C14 * 16384 + (long)C15 * 32768 + (long)C16 * 65536 + (long)C17 * 131072 + (long)C18 * 262144 + (long)C19 * 524288 + (long)C20 * 1048576 + (long)C21 * 2097152 + (long)C22 * 4194304 + (long)C23 * 8388608 + (long)C24 * 16777216 + (long)C25 * 33554432 + (long)C26 * 67108864 + (long)C27 * 134217728 + (long)C28 * 268435456 + (long)C29 * 536870912 + (long)C30 * 1073741824 + (long)C31 * 2147483648 + (long)C32 * 4294967296 + (long)C33 * 8589934592 + (long)C34 * 17179869184 + (long)C35 * 34359738368 + (long)C36 * 68719476736 + (long)C37 * 137438953472 + (long)C38 * 274877906944 + (long)C39 * 549755813888 + (long)C40 * 1 + (long)C41 * 2 + (long)C42 * 4 + (long)C43 * 8 + (long)C44 * 16 + (long)C45 * 32 + (long)C46 * 64 + (long)C47 * 128 + (long)C48 * 256 + (long)C49 * 512 + (long)C50 * 1024 + (long)C51 * 2048 + (long)C52 * 4096 + (long)C53 * 8192;
}
