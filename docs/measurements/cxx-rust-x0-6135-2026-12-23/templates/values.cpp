// buster#6135, X0.2: expressions whose type is settled and whose value waits for a template's arguments. values.sh compares
// the reader's answers with clang's on them.
template <int N> constexpr int plus_one() { return N + 1; }                 // N is an int whatever N is
template <int N> constexpr int nothing() { int local = 7; return local; }   // settled
template <class T> constexpr unsigned long size() { return sizeof(T); }
template <class T> constexpr unsigned long size_of_value(T t) { return sizeof(t) + alignof(T); }
template <class T> struct Holder
{
    static constexpr int count = sizeof(T) / 2;  // an int, from an argument
    static const bool small = sizeof(T) < 4;
    static constexpr int own = 3;
    enum { inside = sizeof(T) };
    int member = 5;
    T value;
    int by_count() const { return count * 2; }
    int by_enum() const { return inside; }
    int by_member() const { return member + 1; }
    int by_this() const { return this->member - own; }
    static int make() { return count; }
    int by_static() { return make(); }
    auto by_auto() { auto x = count; const int y = count; int& z = member; return x + y + z; }
    struct Inner { static constexpr int depth = 4; int level = 1; };
    Inner inner;
    int by_inner() { return Inner::depth + inner.level; } // Inner can be specialized for some T
};
template <class T> int through(const Holder<T>& h) { return h.member + Holder<T>::count; }
template <class T, int N> struct Array { T data[N]; int size() const { return N; } int bytes() const { return sizeof(data); } };
template <class T, int N> int length(const Array<T, N>& a) { return a.size() + sizeof(a.data) / sizeof(a.data[0]); }
template <class... Ts> constexpr int pack() { return sizeof...(Ts) + (sizeof(Ts) + ... + 0); }
template <int N> constexpr int sum() { if constexpr (N == 0) { return 0; } else { return N + sum<N - 1>(); } }
template <int... Ns> constexpr int list() { constexpr int all[] = { Ns... }; int total = 0; for (int x : all) { total += x; } return total + all[0]; }
template <bool B> int branch(int x) { return B ? x : -x; }
template <int N> int cast(double d) { return static_cast<int>(d) + static_cast<char>(N) + int(N) + int{N}; }
template <auto V> auto automatic() { return V; }
template <class T> bool traits() { return __is_same(T, int) || noexcept(T()) || __is_class(Holder<int>); }
template <int N> int* allocate() { return new int[N]{}; }
template <int N> int narrow() { switch (N) { case 1: return 1; default: return N ? 2 : 3; } }

int use()
{
    Holder<char> h{};
    Array<int, 3> a{};
    return plus_one<4>() + nothing<1>() + (int)size<long>() + (int)size_of_value('c') + h.by_count() + h.by_enum() + h.by_member() + h.by_this() + h.by_static() + h.by_auto() + h.by_inner() +
           through(h) + length(a) + a.bytes() + pack<int, char>() + sum<5>() + list<1, 2>() + branch<true>(1) + cast<65>(2.5) + automatic<8>() + traits<long>() + narrow<1>() + (allocate<2>() != nullptr);
}
