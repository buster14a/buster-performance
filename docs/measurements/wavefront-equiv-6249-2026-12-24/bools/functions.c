void ptr_or_uc(_Atomic _Bool* p, unsigned char v) { v = v; *p |= v; }
int val_or_uc(_Atomic _Bool* p, unsigned char v) { v = v; return *p |= v; }
int loc0_or_uc(unsigned char v) { v = v; _Atomic _Bool b = 0; b |= v; return b; }
int mem0_or_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 0; b |= v; return b; }
int dir0_or_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 0; b |= *q; return b; }
int loc1_or_uc(unsigned char v) { v = v; _Atomic _Bool b = 1; b |= v; return b; }
int mem1_or_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 1; b |= v; return b; }
int dir1_or_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 1; b |= *q; return b; }
void ptr_and_uc(_Atomic _Bool* p, unsigned char v) { v = v; *p &= v; }
int val_and_uc(_Atomic _Bool* p, unsigned char v) { v = v; return *p &= v; }
int loc0_and_uc(unsigned char v) { v = v; _Atomic _Bool b = 0; b &= v; return b; }
int mem0_and_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 0; b &= v; return b; }
int dir0_and_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 0; b &= *q; return b; }
int loc1_and_uc(unsigned char v) { v = v; _Atomic _Bool b = 1; b &= v; return b; }
int mem1_and_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 1; b &= v; return b; }
int dir1_and_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 1; b &= *q; return b; }
void ptr_xor_uc(_Atomic _Bool* p, unsigned char v) { v = v; *p ^= v; }
int val_xor_uc(_Atomic _Bool* p, unsigned char v) { v = v; return *p ^= v; }
int loc0_xor_uc(unsigned char v) { v = v; _Atomic _Bool b = 0; b ^= v; return b; }
int mem0_xor_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 0; b ^= v; return b; }
int dir0_xor_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 0; b ^= *q; return b; }
int loc1_xor_uc(unsigned char v) { v = v; _Atomic _Bool b = 1; b ^= v; return b; }
int mem1_xor_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 1; b ^= v; return b; }
int dir1_xor_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 1; b ^= *q; return b; }
void ptr_add_uc(_Atomic _Bool* p, unsigned char v) { v = v; *p += v; }
int val_add_uc(_Atomic _Bool* p, unsigned char v) { v = v; return *p += v; }
int loc0_add_uc(unsigned char v) { v = v; _Atomic _Bool b = 0; b += v; return b; }
int mem0_add_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 0; b += v; return b; }
int dir0_add_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 0; b += *q; return b; }
int loc1_add_uc(unsigned char v) { v = v; _Atomic _Bool b = 1; b += v; return b; }
int mem1_add_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 1; b += v; return b; }
int dir1_add_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 1; b += *q; return b; }
void ptr_sub_uc(_Atomic _Bool* p, unsigned char v) { v = v; *p -= v; }
int val_sub_uc(_Atomic _Bool* p, unsigned char v) { v = v; return *p -= v; }
int loc0_sub_uc(unsigned char v) { v = v; _Atomic _Bool b = 0; b -= v; return b; }
int mem0_sub_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 0; b -= v; return b; }
int dir0_sub_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 0; b -= *q; return b; }
int loc1_sub_uc(unsigned char v) { v = v; _Atomic _Bool b = 1; b -= v; return b; }
int mem1_sub_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 1; b -= v; return b; }
int dir1_sub_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 1; b -= *q; return b; }
void ptr_mul_uc(_Atomic _Bool* p, unsigned char v) { v = v; *p *= v; }
int val_mul_uc(_Atomic _Bool* p, unsigned char v) { v = v; return *p *= v; }
int loc0_mul_uc(unsigned char v) { v = v; _Atomic _Bool b = 0; b *= v; return b; }
int mem0_mul_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 0; b *= v; return b; }
int dir0_mul_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 0; b *= *q; return b; }
int loc1_mul_uc(unsigned char v) { v = v; _Atomic _Bool b = 1; b *= v; return b; }
int mem1_mul_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 1; b *= v; return b; }
int dir1_mul_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 1; b *= *q; return b; }
void ptr_shl_uc(_Atomic _Bool* p, unsigned char v) { v = v; *p <<= v; }
int val_shl_uc(_Atomic _Bool* p, unsigned char v) { v = v; return *p <<= v; }
int loc0_shl_uc(unsigned char v) { v = v; _Atomic _Bool b = 0; b <<= v; return b; }
int mem0_shl_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 0; b <<= v; return b; }
int dir0_shl_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 0; b <<= *q; return b; }
int loc1_shl_uc(unsigned char v) { v = v; _Atomic _Bool b = 1; b <<= v; return b; }
int mem1_shl_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 1; b <<= v; return b; }
int dir1_shl_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 1; b <<= *q; return b; }
void ptr_shr_uc(_Atomic _Bool* p, unsigned char v) { v = v; *p >>= v; }
int val_shr_uc(_Atomic _Bool* p, unsigned char v) { v = v; return *p >>= v; }
int loc0_shr_uc(unsigned char v) { v = v; _Atomic _Bool b = 0; b >>= v; return b; }
int mem0_shr_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 0; b >>= v; return b; }
int dir0_shr_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 0; b >>= *q; return b; }
int loc1_shr_uc(unsigned char v) { v = v; _Atomic _Bool b = 1; b >>= v; return b; }
int mem1_shr_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 1; b >>= v; return b; }
int dir1_shr_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 1; b >>= *q; return b; }
void ptr_div_uc(_Atomic _Bool* p, unsigned char v) { v = v; *p /= v; }
int val_div_uc(_Atomic _Bool* p, unsigned char v) { v = v; return *p /= v; }
int loc0_div_uc(unsigned char v) { v = v; _Atomic _Bool b = 0; b /= v; return b; }
int mem0_div_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 0; b /= v; return b; }
int dir0_div_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 0; b /= *q; return b; }
int loc1_div_uc(unsigned char v) { v = v; _Atomic _Bool b = 1; b /= v; return b; }
int mem1_div_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 1; b /= v; return b; }
int dir1_div_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 1; b /= *q; return b; }
void ptr_rem_uc(_Atomic _Bool* p, unsigned char v) { v = v; *p %= v; }
int val_rem_uc(_Atomic _Bool* p, unsigned char v) { v = v; return *p %= v; }
int loc0_rem_uc(unsigned char v) { v = v; _Atomic _Bool b = 0; b %= v; return b; }
int mem0_rem_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 0; b %= v; return b; }
int dir0_rem_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 0; b %= *q; return b; }
int loc1_rem_uc(unsigned char v) { v = v; _Atomic _Bool b = 1; b %= v; return b; }
int mem1_rem_uc(unsigned char* q) { unsigned char v = *q; v = v; _Atomic _Bool b = 1; b %= v; return b; }
int dir1_rem_uc(unsigned char* q) { unsigned char v; v = v; _Atomic _Bool b = 1; b %= *q; return b; }
void set_uc(_Atomic _Bool* p, unsigned char v) { v = v; *p = v; }
int sel_uc(_Atomic _Bool* p, unsigned char v) { v = v; return *p ? v : 2; }
int both_uc(_Atomic _Bool* p, unsigned char v) { v = v; return *p && v; }
int same_uc(_Atomic _Bool* p, unsigned char v) { v = v; return *p == v; }
_Bool xchg_uc(_Atomic _Bool* p, unsigned char v) { v = v; return __c11_atomic_exchange(p, v, 5); }
_Bool stmt_uc(_Atomic _Bool* p, unsigned char v) { v = v; return ({ *p; v; }); }
void ptr_or_sc(_Atomic _Bool* p, signed char v) { v = v; *p |= v; }
int val_or_sc(_Atomic _Bool* p, signed char v) { v = v; return *p |= v; }
int loc0_or_sc(signed char v) { v = v; _Atomic _Bool b = 0; b |= v; return b; }
int mem0_or_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 0; b |= v; return b; }
int dir0_or_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 0; b |= *q; return b; }
int loc1_or_sc(signed char v) { v = v; _Atomic _Bool b = 1; b |= v; return b; }
int mem1_or_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 1; b |= v; return b; }
int dir1_or_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 1; b |= *q; return b; }
void ptr_and_sc(_Atomic _Bool* p, signed char v) { v = v; *p &= v; }
int val_and_sc(_Atomic _Bool* p, signed char v) { v = v; return *p &= v; }
int loc0_and_sc(signed char v) { v = v; _Atomic _Bool b = 0; b &= v; return b; }
int mem0_and_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 0; b &= v; return b; }
int dir0_and_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 0; b &= *q; return b; }
int loc1_and_sc(signed char v) { v = v; _Atomic _Bool b = 1; b &= v; return b; }
int mem1_and_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 1; b &= v; return b; }
int dir1_and_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 1; b &= *q; return b; }
void ptr_xor_sc(_Atomic _Bool* p, signed char v) { v = v; *p ^= v; }
int val_xor_sc(_Atomic _Bool* p, signed char v) { v = v; return *p ^= v; }
int loc0_xor_sc(signed char v) { v = v; _Atomic _Bool b = 0; b ^= v; return b; }
int mem0_xor_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 0; b ^= v; return b; }
int dir0_xor_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 0; b ^= *q; return b; }
int loc1_xor_sc(signed char v) { v = v; _Atomic _Bool b = 1; b ^= v; return b; }
int mem1_xor_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 1; b ^= v; return b; }
int dir1_xor_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 1; b ^= *q; return b; }
void ptr_add_sc(_Atomic _Bool* p, signed char v) { v = v; *p += v; }
int val_add_sc(_Atomic _Bool* p, signed char v) { v = v; return *p += v; }
int loc0_add_sc(signed char v) { v = v; _Atomic _Bool b = 0; b += v; return b; }
int mem0_add_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 0; b += v; return b; }
int dir0_add_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 0; b += *q; return b; }
int loc1_add_sc(signed char v) { v = v; _Atomic _Bool b = 1; b += v; return b; }
int mem1_add_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 1; b += v; return b; }
int dir1_add_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 1; b += *q; return b; }
void ptr_sub_sc(_Atomic _Bool* p, signed char v) { v = v; *p -= v; }
int val_sub_sc(_Atomic _Bool* p, signed char v) { v = v; return *p -= v; }
int loc0_sub_sc(signed char v) { v = v; _Atomic _Bool b = 0; b -= v; return b; }
int mem0_sub_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 0; b -= v; return b; }
int dir0_sub_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 0; b -= *q; return b; }
int loc1_sub_sc(signed char v) { v = v; _Atomic _Bool b = 1; b -= v; return b; }
int mem1_sub_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 1; b -= v; return b; }
int dir1_sub_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 1; b -= *q; return b; }
void ptr_mul_sc(_Atomic _Bool* p, signed char v) { v = v; *p *= v; }
int val_mul_sc(_Atomic _Bool* p, signed char v) { v = v; return *p *= v; }
int loc0_mul_sc(signed char v) { v = v; _Atomic _Bool b = 0; b *= v; return b; }
int mem0_mul_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 0; b *= v; return b; }
int dir0_mul_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 0; b *= *q; return b; }
int loc1_mul_sc(signed char v) { v = v; _Atomic _Bool b = 1; b *= v; return b; }
int mem1_mul_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 1; b *= v; return b; }
int dir1_mul_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 1; b *= *q; return b; }
void ptr_shl_sc(_Atomic _Bool* p, signed char v) { v = v; *p <<= v; }
int val_shl_sc(_Atomic _Bool* p, signed char v) { v = v; return *p <<= v; }
int loc0_shl_sc(signed char v) { v = v; _Atomic _Bool b = 0; b <<= v; return b; }
int mem0_shl_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 0; b <<= v; return b; }
int dir0_shl_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 0; b <<= *q; return b; }
int loc1_shl_sc(signed char v) { v = v; _Atomic _Bool b = 1; b <<= v; return b; }
int mem1_shl_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 1; b <<= v; return b; }
int dir1_shl_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 1; b <<= *q; return b; }
void ptr_shr_sc(_Atomic _Bool* p, signed char v) { v = v; *p >>= v; }
int val_shr_sc(_Atomic _Bool* p, signed char v) { v = v; return *p >>= v; }
int loc0_shr_sc(signed char v) { v = v; _Atomic _Bool b = 0; b >>= v; return b; }
int mem0_shr_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 0; b >>= v; return b; }
int dir0_shr_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 0; b >>= *q; return b; }
int loc1_shr_sc(signed char v) { v = v; _Atomic _Bool b = 1; b >>= v; return b; }
int mem1_shr_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 1; b >>= v; return b; }
int dir1_shr_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 1; b >>= *q; return b; }
void ptr_div_sc(_Atomic _Bool* p, signed char v) { v = v; *p /= v; }
int val_div_sc(_Atomic _Bool* p, signed char v) { v = v; return *p /= v; }
int loc0_div_sc(signed char v) { v = v; _Atomic _Bool b = 0; b /= v; return b; }
int mem0_div_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 0; b /= v; return b; }
int dir0_div_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 0; b /= *q; return b; }
int loc1_div_sc(signed char v) { v = v; _Atomic _Bool b = 1; b /= v; return b; }
int mem1_div_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 1; b /= v; return b; }
int dir1_div_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 1; b /= *q; return b; }
void ptr_rem_sc(_Atomic _Bool* p, signed char v) { v = v; *p %= v; }
int val_rem_sc(_Atomic _Bool* p, signed char v) { v = v; return *p %= v; }
int loc0_rem_sc(signed char v) { v = v; _Atomic _Bool b = 0; b %= v; return b; }
int mem0_rem_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 0; b %= v; return b; }
int dir0_rem_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 0; b %= *q; return b; }
int loc1_rem_sc(signed char v) { v = v; _Atomic _Bool b = 1; b %= v; return b; }
int mem1_rem_sc(signed char* q) { signed char v = *q; v = v; _Atomic _Bool b = 1; b %= v; return b; }
int dir1_rem_sc(signed char* q) { signed char v; v = v; _Atomic _Bool b = 1; b %= *q; return b; }
void set_sc(_Atomic _Bool* p, signed char v) { v = v; *p = v; }
int sel_sc(_Atomic _Bool* p, signed char v) { v = v; return *p ? v : 2; }
int both_sc(_Atomic _Bool* p, signed char v) { v = v; return *p && v; }
int same_sc(_Atomic _Bool* p, signed char v) { v = v; return *p == v; }
_Bool xchg_sc(_Atomic _Bool* p, signed char v) { v = v; return __c11_atomic_exchange(p, v, 5); }
_Bool stmt_sc(_Atomic _Bool* p, signed char v) { v = v; return ({ *p; v; }); }
void ptr_or_us(_Atomic _Bool* p, unsigned short v) { v = v; *p |= v; }
int val_or_us(_Atomic _Bool* p, unsigned short v) { v = v; return *p |= v; }
int loc0_or_us(unsigned short v) { v = v; _Atomic _Bool b = 0; b |= v; return b; }
int mem0_or_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 0; b |= v; return b; }
int dir0_or_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 0; b |= *q; return b; }
int loc1_or_us(unsigned short v) { v = v; _Atomic _Bool b = 1; b |= v; return b; }
int mem1_or_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 1; b |= v; return b; }
int dir1_or_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 1; b |= *q; return b; }
void ptr_and_us(_Atomic _Bool* p, unsigned short v) { v = v; *p &= v; }
int val_and_us(_Atomic _Bool* p, unsigned short v) { v = v; return *p &= v; }
int loc0_and_us(unsigned short v) { v = v; _Atomic _Bool b = 0; b &= v; return b; }
int mem0_and_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 0; b &= v; return b; }
int dir0_and_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 0; b &= *q; return b; }
int loc1_and_us(unsigned short v) { v = v; _Atomic _Bool b = 1; b &= v; return b; }
int mem1_and_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 1; b &= v; return b; }
int dir1_and_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 1; b &= *q; return b; }
void ptr_xor_us(_Atomic _Bool* p, unsigned short v) { v = v; *p ^= v; }
int val_xor_us(_Atomic _Bool* p, unsigned short v) { v = v; return *p ^= v; }
int loc0_xor_us(unsigned short v) { v = v; _Atomic _Bool b = 0; b ^= v; return b; }
int mem0_xor_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 0; b ^= v; return b; }
int dir0_xor_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 0; b ^= *q; return b; }
int loc1_xor_us(unsigned short v) { v = v; _Atomic _Bool b = 1; b ^= v; return b; }
int mem1_xor_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 1; b ^= v; return b; }
int dir1_xor_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 1; b ^= *q; return b; }
void ptr_add_us(_Atomic _Bool* p, unsigned short v) { v = v; *p += v; }
int val_add_us(_Atomic _Bool* p, unsigned short v) { v = v; return *p += v; }
int loc0_add_us(unsigned short v) { v = v; _Atomic _Bool b = 0; b += v; return b; }
int mem0_add_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 0; b += v; return b; }
int dir0_add_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 0; b += *q; return b; }
int loc1_add_us(unsigned short v) { v = v; _Atomic _Bool b = 1; b += v; return b; }
int mem1_add_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 1; b += v; return b; }
int dir1_add_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 1; b += *q; return b; }
void ptr_sub_us(_Atomic _Bool* p, unsigned short v) { v = v; *p -= v; }
int val_sub_us(_Atomic _Bool* p, unsigned short v) { v = v; return *p -= v; }
int loc0_sub_us(unsigned short v) { v = v; _Atomic _Bool b = 0; b -= v; return b; }
int mem0_sub_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 0; b -= v; return b; }
int dir0_sub_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 0; b -= *q; return b; }
int loc1_sub_us(unsigned short v) { v = v; _Atomic _Bool b = 1; b -= v; return b; }
int mem1_sub_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 1; b -= v; return b; }
int dir1_sub_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 1; b -= *q; return b; }
void ptr_mul_us(_Atomic _Bool* p, unsigned short v) { v = v; *p *= v; }
int val_mul_us(_Atomic _Bool* p, unsigned short v) { v = v; return *p *= v; }
int loc0_mul_us(unsigned short v) { v = v; _Atomic _Bool b = 0; b *= v; return b; }
int mem0_mul_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 0; b *= v; return b; }
int dir0_mul_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 0; b *= *q; return b; }
int loc1_mul_us(unsigned short v) { v = v; _Atomic _Bool b = 1; b *= v; return b; }
int mem1_mul_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 1; b *= v; return b; }
int dir1_mul_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 1; b *= *q; return b; }
void ptr_shl_us(_Atomic _Bool* p, unsigned short v) { v = v; *p <<= v; }
int val_shl_us(_Atomic _Bool* p, unsigned short v) { v = v; return *p <<= v; }
int loc0_shl_us(unsigned short v) { v = v; _Atomic _Bool b = 0; b <<= v; return b; }
int mem0_shl_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 0; b <<= v; return b; }
int dir0_shl_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 0; b <<= *q; return b; }
int loc1_shl_us(unsigned short v) { v = v; _Atomic _Bool b = 1; b <<= v; return b; }
int mem1_shl_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 1; b <<= v; return b; }
int dir1_shl_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 1; b <<= *q; return b; }
void ptr_shr_us(_Atomic _Bool* p, unsigned short v) { v = v; *p >>= v; }
int val_shr_us(_Atomic _Bool* p, unsigned short v) { v = v; return *p >>= v; }
int loc0_shr_us(unsigned short v) { v = v; _Atomic _Bool b = 0; b >>= v; return b; }
int mem0_shr_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 0; b >>= v; return b; }
int dir0_shr_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 0; b >>= *q; return b; }
int loc1_shr_us(unsigned short v) { v = v; _Atomic _Bool b = 1; b >>= v; return b; }
int mem1_shr_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 1; b >>= v; return b; }
int dir1_shr_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 1; b >>= *q; return b; }
void ptr_div_us(_Atomic _Bool* p, unsigned short v) { v = v; *p /= v; }
int val_div_us(_Atomic _Bool* p, unsigned short v) { v = v; return *p /= v; }
int loc0_div_us(unsigned short v) { v = v; _Atomic _Bool b = 0; b /= v; return b; }
int mem0_div_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 0; b /= v; return b; }
int dir0_div_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 0; b /= *q; return b; }
int loc1_div_us(unsigned short v) { v = v; _Atomic _Bool b = 1; b /= v; return b; }
int mem1_div_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 1; b /= v; return b; }
int dir1_div_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 1; b /= *q; return b; }
void ptr_rem_us(_Atomic _Bool* p, unsigned short v) { v = v; *p %= v; }
int val_rem_us(_Atomic _Bool* p, unsigned short v) { v = v; return *p %= v; }
int loc0_rem_us(unsigned short v) { v = v; _Atomic _Bool b = 0; b %= v; return b; }
int mem0_rem_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 0; b %= v; return b; }
int dir0_rem_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 0; b %= *q; return b; }
int loc1_rem_us(unsigned short v) { v = v; _Atomic _Bool b = 1; b %= v; return b; }
int mem1_rem_us(unsigned short* q) { unsigned short v = *q; v = v; _Atomic _Bool b = 1; b %= v; return b; }
int dir1_rem_us(unsigned short* q) { unsigned short v; v = v; _Atomic _Bool b = 1; b %= *q; return b; }
void set_us(_Atomic _Bool* p, unsigned short v) { v = v; *p = v; }
int sel_us(_Atomic _Bool* p, unsigned short v) { v = v; return *p ? v : 2; }
int both_us(_Atomic _Bool* p, unsigned short v) { v = v; return *p && v; }
int same_us(_Atomic _Bool* p, unsigned short v) { v = v; return *p == v; }
_Bool xchg_us(_Atomic _Bool* p, unsigned short v) { v = v; return __c11_atomic_exchange(p, v, 5); }
_Bool stmt_us(_Atomic _Bool* p, unsigned short v) { v = v; return ({ *p; v; }); }
void ptr_or_ui(_Atomic _Bool* p, unsigned v) { v = v; *p |= v; }
int val_or_ui(_Atomic _Bool* p, unsigned v) { v = v; return *p |= v; }
int loc0_or_ui(unsigned v) { v = v; _Atomic _Bool b = 0; b |= v; return b; }
int mem0_or_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 0; b |= v; return b; }
int dir0_or_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 0; b |= *q; return b; }
int loc1_or_ui(unsigned v) { v = v; _Atomic _Bool b = 1; b |= v; return b; }
int mem1_or_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 1; b |= v; return b; }
int dir1_or_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 1; b |= *q; return b; }
void ptr_and_ui(_Atomic _Bool* p, unsigned v) { v = v; *p &= v; }
int val_and_ui(_Atomic _Bool* p, unsigned v) { v = v; return *p &= v; }
int loc0_and_ui(unsigned v) { v = v; _Atomic _Bool b = 0; b &= v; return b; }
int mem0_and_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 0; b &= v; return b; }
int dir0_and_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 0; b &= *q; return b; }
int loc1_and_ui(unsigned v) { v = v; _Atomic _Bool b = 1; b &= v; return b; }
int mem1_and_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 1; b &= v; return b; }
int dir1_and_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 1; b &= *q; return b; }
void ptr_xor_ui(_Atomic _Bool* p, unsigned v) { v = v; *p ^= v; }
int val_xor_ui(_Atomic _Bool* p, unsigned v) { v = v; return *p ^= v; }
int loc0_xor_ui(unsigned v) { v = v; _Atomic _Bool b = 0; b ^= v; return b; }
int mem0_xor_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 0; b ^= v; return b; }
int dir0_xor_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 0; b ^= *q; return b; }
int loc1_xor_ui(unsigned v) { v = v; _Atomic _Bool b = 1; b ^= v; return b; }
int mem1_xor_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 1; b ^= v; return b; }
int dir1_xor_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 1; b ^= *q; return b; }
void ptr_add_ui(_Atomic _Bool* p, unsigned v) { v = v; *p += v; }
int val_add_ui(_Atomic _Bool* p, unsigned v) { v = v; return *p += v; }
int loc0_add_ui(unsigned v) { v = v; _Atomic _Bool b = 0; b += v; return b; }
int mem0_add_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 0; b += v; return b; }
int dir0_add_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 0; b += *q; return b; }
int loc1_add_ui(unsigned v) { v = v; _Atomic _Bool b = 1; b += v; return b; }
int mem1_add_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 1; b += v; return b; }
int dir1_add_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 1; b += *q; return b; }
void ptr_sub_ui(_Atomic _Bool* p, unsigned v) { v = v; *p -= v; }
int val_sub_ui(_Atomic _Bool* p, unsigned v) { v = v; return *p -= v; }
int loc0_sub_ui(unsigned v) { v = v; _Atomic _Bool b = 0; b -= v; return b; }
int mem0_sub_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 0; b -= v; return b; }
int dir0_sub_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 0; b -= *q; return b; }
int loc1_sub_ui(unsigned v) { v = v; _Atomic _Bool b = 1; b -= v; return b; }
int mem1_sub_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 1; b -= v; return b; }
int dir1_sub_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 1; b -= *q; return b; }
void ptr_mul_ui(_Atomic _Bool* p, unsigned v) { v = v; *p *= v; }
int val_mul_ui(_Atomic _Bool* p, unsigned v) { v = v; return *p *= v; }
int loc0_mul_ui(unsigned v) { v = v; _Atomic _Bool b = 0; b *= v; return b; }
int mem0_mul_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 0; b *= v; return b; }
int dir0_mul_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 0; b *= *q; return b; }
int loc1_mul_ui(unsigned v) { v = v; _Atomic _Bool b = 1; b *= v; return b; }
int mem1_mul_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 1; b *= v; return b; }
int dir1_mul_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 1; b *= *q; return b; }
void ptr_shl_ui(_Atomic _Bool* p, unsigned v) { v = v; *p <<= v; }
int val_shl_ui(_Atomic _Bool* p, unsigned v) { v = v; return *p <<= v; }
int loc0_shl_ui(unsigned v) { v = v; _Atomic _Bool b = 0; b <<= v; return b; }
int mem0_shl_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 0; b <<= v; return b; }
int dir0_shl_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 0; b <<= *q; return b; }
int loc1_shl_ui(unsigned v) { v = v; _Atomic _Bool b = 1; b <<= v; return b; }
int mem1_shl_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 1; b <<= v; return b; }
int dir1_shl_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 1; b <<= *q; return b; }
void ptr_shr_ui(_Atomic _Bool* p, unsigned v) { v = v; *p >>= v; }
int val_shr_ui(_Atomic _Bool* p, unsigned v) { v = v; return *p >>= v; }
int loc0_shr_ui(unsigned v) { v = v; _Atomic _Bool b = 0; b >>= v; return b; }
int mem0_shr_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 0; b >>= v; return b; }
int dir0_shr_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 0; b >>= *q; return b; }
int loc1_shr_ui(unsigned v) { v = v; _Atomic _Bool b = 1; b >>= v; return b; }
int mem1_shr_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 1; b >>= v; return b; }
int dir1_shr_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 1; b >>= *q; return b; }
void ptr_div_ui(_Atomic _Bool* p, unsigned v) { v = v; *p /= v; }
int val_div_ui(_Atomic _Bool* p, unsigned v) { v = v; return *p /= v; }
int loc0_div_ui(unsigned v) { v = v; _Atomic _Bool b = 0; b /= v; return b; }
int mem0_div_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 0; b /= v; return b; }
int dir0_div_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 0; b /= *q; return b; }
int loc1_div_ui(unsigned v) { v = v; _Atomic _Bool b = 1; b /= v; return b; }
int mem1_div_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 1; b /= v; return b; }
int dir1_div_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 1; b /= *q; return b; }
void ptr_rem_ui(_Atomic _Bool* p, unsigned v) { v = v; *p %= v; }
int val_rem_ui(_Atomic _Bool* p, unsigned v) { v = v; return *p %= v; }
int loc0_rem_ui(unsigned v) { v = v; _Atomic _Bool b = 0; b %= v; return b; }
int mem0_rem_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 0; b %= v; return b; }
int dir0_rem_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 0; b %= *q; return b; }
int loc1_rem_ui(unsigned v) { v = v; _Atomic _Bool b = 1; b %= v; return b; }
int mem1_rem_ui(unsigned* q) { unsigned v = *q; v = v; _Atomic _Bool b = 1; b %= v; return b; }
int dir1_rem_ui(unsigned* q) { unsigned v; v = v; _Atomic _Bool b = 1; b %= *q; return b; }
void set_ui(_Atomic _Bool* p, unsigned v) { v = v; *p = v; }
int sel_ui(_Atomic _Bool* p, unsigned v) { v = v; return *p ? v : 2; }
int both_ui(_Atomic _Bool* p, unsigned v) { v = v; return *p && v; }
int same_ui(_Atomic _Bool* p, unsigned v) { v = v; return *p == v; }
_Bool xchg_ui(_Atomic _Bool* p, unsigned v) { v = v; return __c11_atomic_exchange(p, v, 5); }
_Bool stmt_ui(_Atomic _Bool* p, unsigned v) { v = v; return ({ *p; v; }); }
void ptr_or_ul(_Atomic _Bool* p, unsigned long v) { v = v; *p |= v; }
int val_or_ul(_Atomic _Bool* p, unsigned long v) { v = v; return *p |= v; }
int loc0_or_ul(unsigned long v) { v = v; _Atomic _Bool b = 0; b |= v; return b; }
int mem0_or_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 0; b |= v; return b; }
int dir0_or_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 0; b |= *q; return b; }
int loc1_or_ul(unsigned long v) { v = v; _Atomic _Bool b = 1; b |= v; return b; }
int mem1_or_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 1; b |= v; return b; }
int dir1_or_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 1; b |= *q; return b; }
void ptr_and_ul(_Atomic _Bool* p, unsigned long v) { v = v; *p &= v; }
int val_and_ul(_Atomic _Bool* p, unsigned long v) { v = v; return *p &= v; }
int loc0_and_ul(unsigned long v) { v = v; _Atomic _Bool b = 0; b &= v; return b; }
int mem0_and_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 0; b &= v; return b; }
int dir0_and_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 0; b &= *q; return b; }
int loc1_and_ul(unsigned long v) { v = v; _Atomic _Bool b = 1; b &= v; return b; }
int mem1_and_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 1; b &= v; return b; }
int dir1_and_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 1; b &= *q; return b; }
void ptr_xor_ul(_Atomic _Bool* p, unsigned long v) { v = v; *p ^= v; }
int val_xor_ul(_Atomic _Bool* p, unsigned long v) { v = v; return *p ^= v; }
int loc0_xor_ul(unsigned long v) { v = v; _Atomic _Bool b = 0; b ^= v; return b; }
int mem0_xor_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 0; b ^= v; return b; }
int dir0_xor_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 0; b ^= *q; return b; }
int loc1_xor_ul(unsigned long v) { v = v; _Atomic _Bool b = 1; b ^= v; return b; }
int mem1_xor_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 1; b ^= v; return b; }
int dir1_xor_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 1; b ^= *q; return b; }
void ptr_add_ul(_Atomic _Bool* p, unsigned long v) { v = v; *p += v; }
int val_add_ul(_Atomic _Bool* p, unsigned long v) { v = v; return *p += v; }
int loc0_add_ul(unsigned long v) { v = v; _Atomic _Bool b = 0; b += v; return b; }
int mem0_add_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 0; b += v; return b; }
int dir0_add_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 0; b += *q; return b; }
int loc1_add_ul(unsigned long v) { v = v; _Atomic _Bool b = 1; b += v; return b; }
int mem1_add_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 1; b += v; return b; }
int dir1_add_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 1; b += *q; return b; }
void ptr_sub_ul(_Atomic _Bool* p, unsigned long v) { v = v; *p -= v; }
int val_sub_ul(_Atomic _Bool* p, unsigned long v) { v = v; return *p -= v; }
int loc0_sub_ul(unsigned long v) { v = v; _Atomic _Bool b = 0; b -= v; return b; }
int mem0_sub_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 0; b -= v; return b; }
int dir0_sub_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 0; b -= *q; return b; }
int loc1_sub_ul(unsigned long v) { v = v; _Atomic _Bool b = 1; b -= v; return b; }
int mem1_sub_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 1; b -= v; return b; }
int dir1_sub_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 1; b -= *q; return b; }
void ptr_mul_ul(_Atomic _Bool* p, unsigned long v) { v = v; *p *= v; }
int val_mul_ul(_Atomic _Bool* p, unsigned long v) { v = v; return *p *= v; }
int loc0_mul_ul(unsigned long v) { v = v; _Atomic _Bool b = 0; b *= v; return b; }
int mem0_mul_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 0; b *= v; return b; }
int dir0_mul_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 0; b *= *q; return b; }
int loc1_mul_ul(unsigned long v) { v = v; _Atomic _Bool b = 1; b *= v; return b; }
int mem1_mul_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 1; b *= v; return b; }
int dir1_mul_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 1; b *= *q; return b; }
void ptr_shl_ul(_Atomic _Bool* p, unsigned long v) { v = v; *p <<= v; }
int val_shl_ul(_Atomic _Bool* p, unsigned long v) { v = v; return *p <<= v; }
int loc0_shl_ul(unsigned long v) { v = v; _Atomic _Bool b = 0; b <<= v; return b; }
int mem0_shl_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 0; b <<= v; return b; }
int dir0_shl_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 0; b <<= *q; return b; }
int loc1_shl_ul(unsigned long v) { v = v; _Atomic _Bool b = 1; b <<= v; return b; }
int mem1_shl_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 1; b <<= v; return b; }
int dir1_shl_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 1; b <<= *q; return b; }
void ptr_shr_ul(_Atomic _Bool* p, unsigned long v) { v = v; *p >>= v; }
int val_shr_ul(_Atomic _Bool* p, unsigned long v) { v = v; return *p >>= v; }
int loc0_shr_ul(unsigned long v) { v = v; _Atomic _Bool b = 0; b >>= v; return b; }
int mem0_shr_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 0; b >>= v; return b; }
int dir0_shr_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 0; b >>= *q; return b; }
int loc1_shr_ul(unsigned long v) { v = v; _Atomic _Bool b = 1; b >>= v; return b; }
int mem1_shr_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 1; b >>= v; return b; }
int dir1_shr_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 1; b >>= *q; return b; }
void ptr_div_ul(_Atomic _Bool* p, unsigned long v) { v = v; *p /= v; }
int val_div_ul(_Atomic _Bool* p, unsigned long v) { v = v; return *p /= v; }
int loc0_div_ul(unsigned long v) { v = v; _Atomic _Bool b = 0; b /= v; return b; }
int mem0_div_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 0; b /= v; return b; }
int dir0_div_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 0; b /= *q; return b; }
int loc1_div_ul(unsigned long v) { v = v; _Atomic _Bool b = 1; b /= v; return b; }
int mem1_div_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 1; b /= v; return b; }
int dir1_div_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 1; b /= *q; return b; }
void ptr_rem_ul(_Atomic _Bool* p, unsigned long v) { v = v; *p %= v; }
int val_rem_ul(_Atomic _Bool* p, unsigned long v) { v = v; return *p %= v; }
int loc0_rem_ul(unsigned long v) { v = v; _Atomic _Bool b = 0; b %= v; return b; }
int mem0_rem_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 0; b %= v; return b; }
int dir0_rem_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 0; b %= *q; return b; }
int loc1_rem_ul(unsigned long v) { v = v; _Atomic _Bool b = 1; b %= v; return b; }
int mem1_rem_ul(unsigned long* q) { unsigned long v = *q; v = v; _Atomic _Bool b = 1; b %= v; return b; }
int dir1_rem_ul(unsigned long* q) { unsigned long v; v = v; _Atomic _Bool b = 1; b %= *q; return b; }
void set_ul(_Atomic _Bool* p, unsigned long v) { v = v; *p = v; }
int sel_ul(_Atomic _Bool* p, unsigned long v) { v = v; return *p ? v : 2; }
int both_ul(_Atomic _Bool* p, unsigned long v) { v = v; return *p && v; }
int same_ul(_Atomic _Bool* p, unsigned long v) { v = v; return *p == v; }
_Bool xchg_ul(_Atomic _Bool* p, unsigned long v) { v = v; return __c11_atomic_exchange(p, v, 5); }
_Bool stmt_ul(_Atomic _Bool* p, unsigned long v) { v = v; return ({ *p; v; }); }
