// buster#6135, X0.4: what both halves know. ours_* and the classes marked "ours" are defined by cases.c's micro-ops; the
// rest by theirs.cpp, which clang++ and g++ compile.
#pragma once
#include <cstring>
#include <exception>
#include <memory>
#include <stdexcept>
#include <typeinfo>

struct Tracker
{
    int* count;
    Tracker(int* c);
    ~Tracker();
};

// Exceptions
struct Base1 { int b; };
struct Derived1 : Base1 { int d; };
int ours_throw_int(int x);
void ours_throw_derived(int v);
int ours_catch_int(int (*f)(int), int x);
int ours_catch_base(void (*f)());
int ours_catch_std(void (*f)());
int ours_cleanup(void (*f)(), int* count);
int ours_stack_args(long (*f)(long, long, long, long, long, long, long, long), int* count);
void ours_rethrow(void (*f)());
void ours_noexcept(void (*f)()) noexcept;

// Sharing: both halves have these
extern int firsts;
extern int deaths;
int first();
inline int shared_value() { return 11; }
inline int shared_var = 5;
inline int& shared_counter() { static int c = first(); return c; }
inline Tracker& shared_tracker() { static Tracker t(&deaths); return t; }
int (*ours_shared_address())();
int* ours_var_address();
int* ours_counter_address();
Tracker* ours_tracker_address();

// Classes
struct Animal { int legs = 4; virtual ~Animal(); virtual int speak(); };
struct Dog : Animal { int age; explicit Dog(int a); ~Dog() override; int speak() override; }; // ours
Animal* ours_new_dog(int age);
int ours_dog_age(Animal* a);
const std::type_info& ours_type(Animal* a);

struct V { int v = 1; virtual int vf(); virtual ~V(); };                         // theirs
struct L : virtual V { int l = 2; int vf() override; ~L() override; };           // theirs
struct R : virtual V { int r = 3; virtual R* self(); ~R() override; };           // theirs
struct D : L, R { int d = 4; D(); int vf() override; D* self() override; ~D() override; }; // ours
D* ours_new_d();

struct M { int a; int plain(int x); virtual int virt(int x); };
int ours_call_member(M* m, int (M::*p)(int), int x);
int (M::*ours_make_member(bool virt))(int);

// Calls
std::unique_ptr<int> ours_make_unique(int v);
int ours_take_unique(std::unique_ptr<int> p);
int ours_pass_unique(int (*f)(std::unique_ptr<int>), int v);
