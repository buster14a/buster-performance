// buster#6135, X0.4: the half that clang++ and g++ compile. Every check prints a line when it fails.
#include "theirs.h"
#include <cstdio>
#include <cstdlib>
#include <new>
#include <string>

// Every allocation is counted, so that memory which isn't given back shows.
static long live;
void* operator new(std::size_t n) { live += 1; return malloc(n); }
void operator delete(void* p) noexcept { live -= p != nullptr; free(p); }
void operator delete(void* p, std::size_t) noexcept { live -= p != nullptr; free(p); }

static int failures;
static int checks;
static void check(bool ok, const char* what)
{
    checks += 1;
    if (!ok)
    {
        failures += 1;
        printf("FAIL %s\n", what);
    }
}

int deaths;
int firsts;
int first()
{
    firsts += 1;
    if (firsts == 1)
    {
        throw 9;
    }
    return 21;
}
Tracker::Tracker(int* c) : count(c) {}
Tracker::~Tracker() { *count += 1; }

Animal::~Animal() {}
int Animal::speak() { return 1; }
// What an object answers while a part of it is being destroyed: that part's own functions, from the construction vtables.
static int v_deaths, l_dying, r_dying;
static __attribute__((noinline)) int ask(V* v) { return v->vf(); }
int V::vf() { return v; }
V::~V() { v_deaths += 1; }
int L::vf() { return v + l; }
L::~L() { l_dying = ask(this); }
R* R::self() { return this; }
R::~R() { r_dying = ask(this); }
int M::plain(int x) { return a + x; }
int M::virt(int x) { return a * x; }

static int thrower(int x)
{
    if (x > 0)
    {
        throw x;
    }
    return x - 1;
}
static void throw_derived() { throw Derived1{ { 31 }, 32 }; }
static void throw_string() { throw std::string("other"); }
static void throw_runtime() { throw std::runtime_error("seven c"); }
static void quiet() {}
static long sum8(long a, long b, long c, long d, long e, long f, long g, long h) { return a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + 7 * g + 8 * h; }
static long throw8(long, long, long, long, long, long, long g, long h) { throw (int)(g * 10 + h); }

static void exceptions()
{
    int caught = 0;
    try { ours_throw_int(42); } catch (int e) { caught = e; }
    check(caught == 42, "ours throws int, theirs catches it");
    caught = 0;
    try { ours_throw_derived(7); } catch (Base1& b) { caught = b.b; }
    check(caught == 7, "ours throws a derived class, theirs catches its base");
    try { ours_throw_derived(8); } catch (Derived1& d) { caught = d.d; }
    check(caught == 9, "ours throws a class, theirs catches it");
    check(ours_catch_int(thrower, 5) == 6, "theirs throws int, ours catches it");
    check(ours_catch_int(thrower, -5) == -6, "nothing thrown through ours");
    check(ours_catch_base(throw_derived) == 31, "theirs throws a derived class, ours catches its base");
    check(ours_catch_base(throw_string) == -1, "theirs throws another type, ours catches everything");
    check(ours_catch_base(quiet) == 0, "nothing thrown at a function with two handlers");
    check(ours_catch_std(throw_runtime) == 7, "theirs throws std::runtime_error, ours catches std::exception");
    caught = 0;
    try { ours_catch_std(throw_string); } catch (std::string& s) { caught = (int)s.size(); }
    check(caught == 5, "an exception that ours doesn't catch passes through it");
    int count = 0;
    check(ours_cleanup(quiet, &count) == 1 && count == 1, "ours destroys its local on return");
    caught = 0;
    try { ours_cleanup(throw_string, &count); } catch (std::string&) { caught = 1; }
    check(caught == 1 && count == 2, "ours destroys its local when an exception passes");
    count = 0;
    check(ours_stack_args(sum8, &count) == 204 && count == 1, "arguments on the stack");
    check(ours_stack_args(throw8, &count) == 1002 && count == 2, "a landing pad behind a call with arguments on the stack");
    caught = 0;
    try { ours_rethrow(throw_runtime); } catch (std::exception& e) { caught = (int)strlen(e.what()); }
    check(caught == 7, "ours catches and throws again");
}

static void sharing()
{
    check(ours_shared_address() == &shared_value, "one address for an inline function");
    check(ours_shared_address()() == 11, "an inline function's code");
    check(ours_var_address() == &shared_var && shared_var == 5, "one inline variable");
    int caught = 0;
    try { ours_counter_address(); } catch (int e) { caught = e; }
    check(caught == 9 && firsts == 1, "a static local whose initializer throws");
    int* const mine = &shared_counter();
    check(ours_counter_address() == mine && *mine == 21 && firsts == 2, "one static local, initialized once");
    check(ours_tracker_address() == &shared_tracker(), "one static object with a destructor");
}

struct Puppy : Dog
{
    Puppy() : Dog(1) {}
    int speak() override { return 2 * Dog::speak(); }
};
struct E : D
{
    int e = 5;
    int vf() override { return D::vf() + e; }
};

static void classes()
{
    Animal* const dog = ours_new_dog(3);
    check(dog->speak() == 103 && dog->legs == 4, "a virtual call into ours");
    check(dynamic_cast<Dog*>(dog) != nullptr && dynamic_cast<Dog*>(dog)->age == 3, "theirs casts to ours");
    check(typeid(*dog) == typeid(Dog), "typeid of ours");
    check(&ours_type(dog) == &typeid(Dog) || ours_type(dog) == typeid(Dog), "ours reads a type's description");
    check(ours_dog_age(dog) == 3, "ours casts to its class");
    Animal plain;
    check(ours_dog_age(&plain) == -1, "ours casts what isn't one");
    check(ours_type(&plain) == typeid(Animal), "ours reads theirs' description");
    {
        Puppy puppy;
        Animal& a = puppy;
        check(a.speak() == 202 && ours_dog_age(&a) == 1, "theirs derives from ours");
    }
    delete dog;

    D* const d = ours_new_d();
    V* const v = d;
    L* const l = d;
    R* const r = d;
    check(d->vf() == 10 && v->vf() == 10 && l->vf() == 10, "a virtual base's function, by a thunk through the vtable");
    check(r->self() == r && d->self() == d, "a covariant result");
    check(dynamic_cast<D*>(v) == d && dynamic_cast<D*>(r) == d && dynamic_cast<L*>(r) == l, "casts across a virtual base");
    delete v;
    check(v_deaths == 1 && l_dying == 3 && r_dying == 1, "destroyed through the virtual base, part by part");
    {
        E e;
        V& ev = e;
        check(ev.vf() == 15, "theirs derives from ours with a virtual base");
        l_dying = r_dying = 0;
    }
    check(v_deaths == 2 && l_dying == 3 && r_dying == 1, "destroyed as a part of theirs");
    R* const again = ours_new_d();
    delete again;
    check(v_deaths == 3, "destroyed through the second base");
    D* const raw = ours_new_d();
    static_cast<R*>(raw)->~R();
    check(v_deaths == 4, "a destructor alone, through the second base");
    operator delete(raw);
    D* const raw2 = ours_new_d();
    static_cast<V*>(raw2)->~V();
    check(v_deaths == 5, "a destructor alone, through the virtual base");
    operator delete(raw2);
}

struct N
{
    int c;
    int other(int x) { return c - x; }
    virtual int late(int x) { return c + x; }
};
struct Both : M, N {};

static int take(std::unique_ptr<int> p) { return *p + 1; }
static int take_and_throw(std::unique_ptr<int> p) { throw *p; }

static void calls()
{
    M m;
    m.a = 6;
    check(ours_call_member(&m, &M::plain, 4) == 10, "ours calls through a member pointer");
    check(ours_call_member(&m, &M::virt, 4) == 24, "ours calls a virtual function through a member pointer");
    Both both;
    both.a = 1;
    both.c = 50;
    int (Both::*p)(int) = &N::other;
    check(ours_call_member(&both, static_cast<int (M::*)(int)>(p), 8) == 42, "a member pointer that adjusts this");
    p = &N::late;
    check(ours_call_member(&both, static_cast<int (M::*)(int)>(p), 8) == 58, "a virtual one that adjusts this");
    check((m.*ours_make_member(false))(1) == 7 && (m.*ours_make_member(true))(3) == 18, "ours returns member pointers");
    check(*ours_make_unique(17) == 17, "ours returns a unique_ptr");
    check(ours_take_unique(std::make_unique<int>(18)) == 18, "ours takes a unique_ptr");
    check(ours_pass_unique(take, 19) == 20, "ours passes a unique_ptr");
    int caught = 0;
    try { ours_pass_unique(take_and_throw, 23); } catch (int e) { caught = e; }
    check(caught == 23, "ours frees its argument when the call throws");
}

int main(int argc, char** argv)
{
    if (argc > 1)
    {
        std::set_terminate([] { _Exit(7); });
        // Through a pointer that doesn't say noexcept: otherwise the caller itself ends the program.
        void (*volatile f)(void (*)()) = ours_noexcept;
        try { f(throw_string); } catch (...) { return 3; }
        return 1;
    }
    // Runs behind the shared static's destructor, because it is registered first.
    atexit([] {
        if (deaths != 1)
        {
            printf("FAIL the shared static is destroyed once, not %d times\n", deaths);
            fflush(stdout);
            _Exit(1);
        }
    });
    exceptions();
    sharing();
    const long before = live;
    classes();
    check(live == before, "the classes' memory is given back");
    calls();
    check(live == before, "the arguments' memory is given back");
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
