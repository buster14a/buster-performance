export uniform uint64 plain_compact_u8(uniform uint8 dst[], const uniform uint8 src[], uniform uint64 n, uniform uint8 t)
{
    uniform uint64 k = 0; foreach (i = 0 ... (uniform int32)n) { const uint8 v = src[i]; if (v < t) { k += packed_store_active(&dst[k], v); } } return k;
}
