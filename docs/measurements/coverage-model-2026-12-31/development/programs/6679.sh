# issue: 6679
# on: cc O2
# what: a 16-byte __atomic_store_n writes only 8 bytes
. "$LIB"
cat > a.c <<'E'
typedef unsigned __int128 U;
static U x = ((U)3 << 64) + 7;
int main(void)
{
    __atomic_store_n(&x, (U)5, 0);
    return x != 5;
}
E
LIBS=-latomic same a.c
