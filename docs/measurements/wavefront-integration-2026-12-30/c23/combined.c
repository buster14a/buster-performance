#define bool unsigned
#define typeof_unqual(T) unsigned
static bool one = 1;
static typeof_unqual(int) two = 2;
#undef bool
#undef typeof_unqual
static_assert(1'024 == 1024);
static_assert(_Generic(one, unsigned: 1, default: 0));
static_assert(_Generic(two, unsigned: 1, default: 0));
int main(void)
{
    const unsigned source = 1'023u;
    typeof_unqual(source) mutable = source;
    auto answer = (typeof(mutable)) (mutable + one);
    auto state = (bool)(answer == 1'024u);
    static_assert(_Generic(answer, unsigned: 1, default: 0));
    static_assert(_Generic(state, bool: 1, default: 0));
    return state == true && !false && ++mutable == answer ? 0 : 1;
}
