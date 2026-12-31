#if !__has_builtin(__builtin_rotateleft32) || !__has_builtin(__builtin_rotateright32)
#error rotate32
#endif
#if !__has_builtin(__builtin_rotateleft64) || !__has_builtin(__builtin_rotateright64)
#error rotate64
#endif
#if !__has_builtin(__builtin_bitreverse8) || !__has_builtin(__builtin_bitreverse16)
#error reverse8_16
#endif
#if !__has_builtin(__builtin_bitreverse32) || !__has_builtin(__builtin_bitreverse64)
#error reverse32_64
#endif
#if __has_builtin(__builtin_bitreverse128) || __has_builtin(__builtin_rotateleft65)
#error unexpected width
#endif
int f(void) { return 1; }
