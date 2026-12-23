// buster#6135, X0.4: the cases of theirs.h that are "ours", as hand-written micro-ops. usage: cases OUT.o
#define BUSTER_WF_X0_CASES 1
#include "buster/compiler/c_wavefront.c"
#include "object.h"

static void resume(int32_t slot)
{
    load(RDI, RBP, slot);
    call("_Unwind_Resume");
}

static void exceptions(void)
{
    // throw x;
    begin("_Z14ours_throw_inti", false, 16);
    store32(RBP, -4, RDI);
    movi(RDI, 4);
    call("__cxa_allocate_exception");
    load32(RCX, RBP, -4);
    store32(RAX, 0, RCX);
    mov(RDI, RAX);
    got(RSI, "_ZTIi");
    movi(RDX, 0);
    call("__cxa_throw");
    end();

    // throw Derived1{ v, v + 1 }; with a description that both halves may have
    const uint32_t name = section(".rodata._ZTS8Derived1", SHT_PROGBITS, SHF_ALLOC, 1, group_of("_ZTS8Derived1"));
    put(name, "8Derived1", 10);
    define("_ZTS8Derived1", name, 0, 10, STB_WEAK, STT_OBJECT);
    const uint32_t info = section(".data.rel.ro._ZTI8Derived1", SHT_PROGBITS, SHF_ALLOC | SHF_WRITE, 8, group_of("_ZTI8Derived1"));
    put_address(info, "_ZTVN10__cxxabiv120__si_class_type_infoE", 16);
    put_address(info, "_ZTS8Derived1", 0);
    put_address(info, "_ZTI5Base1", 0);
    define("_ZTI8Derived1", info, 0, 24, STB_WEAK, STT_OBJECT);
    const uint32_t base_name = section(".rodata._ZTS5Base1", SHT_PROGBITS, SHF_ALLOC, 1, group_of("_ZTS5Base1"));
    put(base_name, "5Base1", 7);
    define("_ZTS5Base1", base_name, 0, 7, STB_WEAK, STT_OBJECT);
    const uint32_t base = section(".data.rel.ro._ZTI5Base1", SHT_PROGBITS, SHF_ALLOC | SHF_WRITE, 8, group_of("_ZTI5Base1"));
    put_address(base, "_ZTVN10__cxxabiv117__class_type_infoE", 16);
    put_address(base, "_ZTS5Base1", 0);
    define("_ZTI5Base1", base, 0, 16, STB_WEAK, STT_OBJECT);
    begin("_Z18ours_throw_derivedi", false, 16);
    store32(RBP, -4, RDI);
    movi(RDI, 8);
    call("__cxa_allocate_exception");
    load32(RCX, RBP, -4);
    store32(RAX, 0, RCX);
    addi(RCX, 1);
    store32(RAX, 4, RCX);
    mov(RDI, RAX);
    address(RSI, "_ZTI8Derived1");
    movi(RDX, 0);
    call("__cxa_throw");
    end();

    // try { return f(x); } catch (int e) { return e + 1; }
    begin("_Z14ours_catch_intPFiiEi", false, 16);
    {
        const uint32_t pad = label();
        const uint32_t type = catches("_ZTIi");
        mov(RAX, RDI);
        mov32(RDI, RSI);
        try_call_reg(RAX, pad, actions(1, (const int8_t[]){ (int8_t)type }));
        leave();
        place(pad);
        mov(RDI, RAX);
        call("__cxa_begin_catch");
        load32(RCX, RAX, 0);
        addi(RCX, 1);
        store32(RBP, -4, RCX);
        call("__cxa_end_catch");
        load32(RAX, RBP, -4);
        leave();
    }
    end();

    // try { f(); return 0; } catch (Base1& b) { return b.b; } catch (...) { return -1; }
    begin("_Z15ours_catch_basePFvvE", false, 16);
    {
        const uint32_t pad = label();
        const uint32_t other = label();
        const uint32_t first = catches("_ZTI5Base1");
        const uint32_t any = catches(NULL);
        try_call_reg(RDI, pad, actions(2, (const int8_t[]){ (int8_t)first, (int8_t)any }));
        movi(RAX, 0);
        leave();
        place(pad);
        mov(RDI, RAX);
        cmpi32(RDX, (int32_t)first);
        jcc(WF_CC_NE, other);
        call("__cxa_begin_catch");
        load32(RCX, RAX, 0);
        store32(RBP, -4, RCX);
        call("__cxa_end_catch");
        load32(RAX, RBP, -4);
        leave();
        place(other);
        call("__cxa_begin_catch");
        call("__cxa_end_catch");
        movi(RAX, -1);
        leave();
    }
    end();

    // try { f(); return 0; } catch (std::exception& e) { return strlen(e.what()); }
    begin("_Z14ours_catch_stdPFvvE", false, 16);
    {
        const uint32_t pad = label();
        const uint32_t type = catches("_ZTISt9exception");
        try_call_reg(RDI, pad, actions(1, (const int8_t[]){ (int8_t)type }));
        movi(RAX, 0);
        leave();
        place(pad);
        mov(RDI, RAX);
        call("__cxa_begin_catch");
        mov(RDI, RAX);
        load(RCX, RAX, 0);
        load(RCX, RCX, 16);
        call_reg(RCX);
        mov(RDI, RAX);
        call("strlen");
        store32(RBP, -4, RAX);
        call("__cxa_end_catch");
        load32(RAX, RBP, -4);
        leave();
    }
    end();

    // Tracker t(count); f(); return *count;
    begin("_Z12ours_cleanupPFvvEPi", false, 48);
    {
        const uint32_t pad = label();
        store(RBP, -8, RDI);
        store(RBP, -40, RSI);
        lea(RDI, RBP, -24);
        call("_ZN7TrackerC1EPi");
        load(RAX, RBP, -8);
        try_call_reg(RAX, pad, 0);
        lea(RDI, RBP, -24);
        call("_ZN7TrackerD1Ev");
        load(RAX, RBP, -40);
        load32(RAX, RAX, 0);
        leave();
        place(pad);
        store(RBP, -32, RAX);
        lea(RDI, RBP, -24);
        call("_ZN7TrackerD1Ev");
        resume(-32);
    }
    end();

    // Tracker t(count); try { return f(1, ..., 8); } catch (...) { return *count + 1000; }  with two arguments on the stack
    begin("_Z15ours_stack_argsPFlllllllllEPi", false, 48);
    {
        const uint32_t pad = label();
        const uint32_t any = catches(NULL);
        store(RBP, -8, RDI);
        store(RBP, -40, RSI);
        lea(RDI, RBP, -24);
        call("_ZN7TrackerC1EPi");
        op(WF_MOP_SUB_RI, 3, RSP, 0, 0, 0, 16);
        movi(RAX, 7);
        store(RSP, 0, RAX);
        movi(RAX, 8);
        store(RSP, 8, RAX);
        movi(RDI, 1);
        movi(RSI, 2);
        movi(RDX, 3);
        movi(RCX, 4);
        movi(R8, 5);
        movi(R9, 6);
        load(RAX, RBP, -8);
        try_call_reg(RAX, pad, actions(1, (const int8_t[]){ (int8_t)any }));
        addi(RSP, 16);
        store(RBP, -32, RAX);
        lea(RDI, RBP, -24);
        call("_ZN7TrackerD1Ev");
        load(RAX, RBP, -32);
        leave();
        place(pad);
        lea(RSP, RBP, -48); // the arguments are still on the stack here
        mov(RDI, RAX);
        call("__cxa_begin_catch");
        lea(RDI, RBP, -24);
        call("_ZN7TrackerD1Ev");
        call("__cxa_end_catch");
        load(RAX, RBP, -40);
        load32(RAX, RAX, 0);
        addi(RAX, 1000);
        leave();
    }
    end();

    // try { f(); } catch (...) { throw; }
    begin("_Z12ours_rethrowPFvvE", false, 16);
    {
        const uint32_t pad = label();
        const uint32_t again = label();
        const uint32_t any = catches(NULL);
        try_call_reg(RDI, pad, actions(1, (const int8_t[]){ (int8_t)any }));
        leave();
        place(pad);
        mov(RDI, RAX);
        call("__cxa_begin_catch");
        try_call("__cxa_rethrow", again, 0);
        place(again);
        store(RBP, -8, RAX);
        call("__cxa_end_catch");
        resume(-8);
    }
    end();

    // noexcept: nothing in the table lets an exception out
    begin("_Z13ours_noexceptPFvvE", false, 16);
    call_reg(RDI);
    leave();
    fn->table = true;
    fn->closed = true;
    end();
}

static void variable(const char* name, uint32_t size, uint32_t align, const void* bytes)
{
    char text[256];
    snprintf(text, sizeof(text), bytes != NULL ? ".data.%s" : ".bss.%s", name);
    const uint32_t s = section(text, bytes != NULL ? SHT_PROGBITS : SHT_NOBITS, SHF_ALLOC | SHF_WRITE, align, group_of(name));
    if (bytes != NULL)
    {
        put(s, bytes, size);
    }
    else
    {
        ob_sections[s].size = size;
    }
    define(name, s, 0, size, STB_WEAK, STT_OBJECT);
}

// A function-local static: checks the guard, takes it, makes the object, and gives the guard back if that throws.
static void guarded(const char* function, const char* object, const char* guard, void (*make)(const char*, uint32_t))
{
    begin(function, true, 16);
    const uint32_t have = label();
    const uint32_t pad = label();
    address(RAX, guard);
    op(WF_MOP_LOAD_DISP8U, 2, RAX, RAX, 0, 0, 0);
    cmpi32(RAX, 0);
    jcc(WF_CC_NE, have);
    address(RDI, guard);
    call("__cxa_guard_acquire");
    cmpi32(RAX, 0);
    jcc(WF_CC_E, have);
    make(object, pad);
    address(RDI, guard);
    call("__cxa_guard_release");
    place(have);
    address(RAX, object);
    leave();
    place(pad);
    store(RBP, -8, RAX);
    address(RDI, guard);
    call("__cxa_guard_abort");
    resume(-8);
    end();
}

static void make_counter(const char* object, uint32_t pad)
{
    try_call("_Z5firstv", pad, 0);
    address(RCX, object);
    store32(RCX, 0, RAX);
}

static void make_tracker(const char* object, uint32_t pad)
{
    address(RDI, object);
    got(RSI, "deaths");
    try_call("_ZN7TrackerC1EPi", pad, 0);
    got(RDI, "_ZN7TrackerD1Ev");
    address(RSI, object);
    address(RDX, "__dso_handle");
    call("__cxa_atexit");
}

static void sharing(void)
{
    begin("_Z12shared_valuev", true, 0);
    movi(RAX, 11);
    leave();
    end();
    begin("_Z19ours_shared_addressv", false, 0);
    address(RAX, "_Z12shared_valuev");
    leave();
    end();
    static const int32_t five = 5;
    variable("shared_var", 4, 4, &five);
    begin("_Z16ours_var_addressv", false, 0);
    address(RAX, "shared_var");
    leave();
    end();
    variable("_ZZ14shared_countervE1c", 4, 4, NULL);
    variable("_ZGVZ14shared_countervE1c", 8, 8, NULL);
    guarded("_Z14shared_counterv", "_ZZ14shared_countervE1c", "_ZGVZ14shared_countervE1c", make_counter);
    begin("_Z20ours_counter_addressv", false, 0);
    call("_Z14shared_counterv");
    leave();
    end();
    variable("_ZZ14shared_trackervE1t", 8, 8, NULL);
    variable("_ZGVZ14shared_trackervE1t", 8, 8, NULL);
    guarded("_Z14shared_trackerv", "_ZZ14shared_trackervE1t", "_ZGVZ14shared_trackervE1t", make_tracker);
    begin("_Z20ours_tracker_addressv", false, 0);
    call("_Z14shared_trackerv");
    leave();
    end();
    ob_symbols[sym("__dso_handle")].visibility = STV_HIDDEN;
}

// One table: numbers, and names with an addend.
typedef struct Slot Slot;
struct Slot
{
    const char* name;
    int64_t value;
};

static void table_of(const char* name, uint32_t count, const Slot* slots, bool shared)
{
    char text[256];
    snprintf(text, sizeof(text), ".data.rel.ro.%s", name);
    const uint32_t s = section(text, SHT_PROGBITS, SHF_ALLOC | SHF_WRITE, 8, shared ? group_of(name) : 0);
    for (uint32_t i = 0; i < count; i += 1)
    {
        if (slots[i].name != NULL)
        {
            put_address(s, slots[i].name, slots[i].value);
        }
        else
        {
            put_u64(s, (uint64_t)slots[i].value);
        }
    }
    define(name, s, 0, 8u * count, shared ? STB_WEAK : STB_GLOBAL, STT_OBJECT);
}
#define TABLE(name, shared, ...) table_of(name, sizeof((const Slot[]){ __VA_ARGS__ }) / sizeof(Slot), (const Slot[]){ __VA_ARGS__ }, shared)
#define N(value) { NULL, (value) }
#define A(name) { (name), 0 }
#define AT(name, addend) { (name), (addend) }

static void type_name(const char* symbol, const char* text)
{
    char name[256];
    snprintf(name, sizeof(name), ".rodata.%s", symbol);
    const uint32_t s = section(name, SHT_PROGBITS, SHF_ALLOC, 1, 0);
    put(s, text, (uint32_t)strlen(text) + 1u);
    define(symbol, s, 0, (uint32_t)strlen(text) + 1u, STB_GLOBAL, STT_OBJECT);
}

// Two names for one body: what a constructor's and a destructor's variants are where they do the same.
static void alias(const char* name, const char* of)
{
    const ObSymbol o = ob_symbols[sym(of)];
    define(name, o.section, o.value, o.size, o.bind, o.type);
}

static void classes(void)
{
    // Animal's constructor is implicit: every object that needs it has it.
    begin("_ZN6AnimalC2Ev", true, 0);
    got(RAX, "_ZTV6Animal");
    addi(RAX, 16);
    store(RDI, 0, RAX);
    movi(RAX, 4);
    store32(RDI, 8, RAX);
    leave();
    end();

    TABLE("_ZTV3Dog", false, N(0), A("_ZTI3Dog"), A("_ZN3DogD1Ev"), A("_ZN3DogD0Ev"), A("_ZN3Dog5speakEv"));
    type_name("_ZTS3Dog", "3Dog");
    TABLE("_ZTI3Dog", false, AT("_ZTVN10__cxxabiv120__si_class_type_infoE", 16), A("_ZTS3Dog"), A("_ZTI6Animal"));
    begin("_ZN3DogC2Ei", false, 16);
    store(RBP, -8, RDI);
    store32(RBP, -12, RSI);
    call("_ZN6AnimalC2Ev");
    load(RDI, RBP, -8);
    address(RAX, "_ZTV3Dog");
    addi(RAX, 16);
    store(RDI, 0, RAX);
    load32(RAX, RBP, -12);
    store32(RDI, 12, RAX);
    leave();
    end();
    begin("_ZN3DogD2Ev", false, 0);
    address(RAX, "_ZTV3Dog");
    addi(RAX, 16);
    store(RDI, 0, RAX);
    call("_ZN6AnimalD2Ev");
    leave();
    end();
    begin("_ZN3DogD0Ev", false, 16);
    store(RBP, -8, RDI);
    call("_ZN3DogD1Ev");
    load(RDI, RBP, -8);
    movi(RSI, 16);
    call("_ZdlPvm");
    leave();
    end();
    begin("_ZN3Dog5speakEv", false, 0);
    load32(RAX, RDI, 12);
    addi(RAX, 100);
    leave();
    end();
    // Animal* ours_new_dog(int age) { return new Dog(age); }  the memory goes back if the constructor throws
    begin("_Z12ours_new_dogi", false, 32);
    {
        const uint32_t pad = label();
        store32(RBP, -4, RDI);
        movi(RDI, 16);
        call("_Znwm");
        store(RBP, -16, RAX);
        mov(RDI, RAX);
        load32(RSI, RBP, -4);
        try_call("_ZN3DogC1Ei", pad, 0);
        load(RAX, RBP, -16);
        leave();
        place(pad);
        store(RBP, -24, RAX);
        load(RDI, RBP, -16);
        movi(RSI, 16);
        call("_ZdlPvm");
        resume(-24);
    }
    end();
    // Dog* d = dynamic_cast<Dog*>(a); return d ? d->age : -1;
    begin("_Z12ours_dog_ageP6Animal", false, 0);
    {
        const uint32_t none = label();
        test(RDI, RDI);
        jcc(WF_CC_E, none);
        got(RSI, "_ZTI6Animal");
        address(RDX, "_ZTI3Dog");
        movi(RCX, 0);
        call("__dynamic_cast");
        test(RAX, RAX);
        jcc(WF_CC_E, none);
        load32(RAX, RAX, 12);
        leave();
        place(none);
        movi(RAX, -1);
        leave();
    }
    end();
    // return typeid(*a);
    begin("_Z9ours_typeP6Animal", false, 0);
    load(RAX, RDI, 0);
    load(RAX, RAX, -8);
    leave();
    end();
}

static void virtual_bases(void)
{
    static const char* const parts[2] = { "_ZN1LC2Ev", "_ZN1RC2Ev" };
    TABLE("_ZTV1D", false, N(32), N(0), A("_ZTI1D"), A("_ZN1D2vfEv"), A("_ZN1DD1Ev"), A("_ZN1DD0Ev"), A("_ZN1D4selfEv"),
          N(16), N(-16), A("_ZTI1D"), A("_ZTchn16_h16_N1D4selfEv"), A("_ZThn16_N1DD1Ev"), A("_ZThn16_N1DD0Ev"),
          N(-32), N(-32), N(-32), A("_ZTI1D"), A("_ZTv0_n24_N1D2vfEv"), A("_ZTv0_n32_N1DD1Ev"), A("_ZTv0_n32_N1DD0Ev"));
    TABLE("_ZTC1D0_1L", false, N(32), N(0), A("_ZTI1L"), A("_ZN1L2vfEv"), A("_ZN1LD1Ev"), A("_ZN1LD0Ev"),
          N(-32), N(-32), N(-32), A("_ZTI1L"), A("_ZTv0_n24_N1L2vfEv"), A("_ZTv0_n32_N1LD1Ev"), A("_ZTv0_n32_N1LD0Ev"));
    TABLE("_ZTC1D16_1R", false, N(16), N(0), A("_ZTI1R"), A("_ZN1R4selfEv"), A("_ZN1RD1Ev"), A("_ZN1RD0Ev"),
          N(-16), N(0), N(-16), A("_ZTI1R"), A("_ZN1V2vfEv"), A("_ZTv0_n32_N1RD1Ev"), A("_ZTv0_n32_N1RD0Ev"));
    TABLE("_ZTT1D", false, AT("_ZTV1D", 24), AT("_ZTC1D0_1L", 24), AT("_ZTC1D0_1L", 80), AT("_ZTC1D16_1R", 24), AT("_ZTC1D16_1R", 80), AT("_ZTV1D", 136), AT("_ZTV1D", 80));
    type_name("_ZTS1D", "1D");
    TABLE("_ZTI1D", false, AT("_ZTVN10__cxxabiv121__vmi_class_type_infoE", 16), A("_ZTS1D"), N(2 | (INT64_C(2) << 32)), A("_ZTI1L"), N(2), A("_ZTI1R"), N(4098));

    // The parts' implicit constructors.
    begin("_ZN1VC2Ev", true, 0);
    got(RAX, "_ZTV1V");
    addi(RAX, 16);
    store(RDI, 0, RAX);
    movi(RAX, 1);
    store32(RDI, 8, RAX);
    leave();
    end();
    for (uint32_t i = 0; i < 2; i += 1)
    {
        // (this, vtt): the vtable that the object has while this part is built
        begin(parts[i], true, 0);
        load(RAX, RSI, 0);
        store(RDI, 0, RAX);
        load(RCX, RAX, -24);
        add(RCX, RDI);
        load(RAX, RSI, 8);
        store(RCX, 0, RAX);
        movi(RAX, 2 + (int32_t)i);
        store32(RDI, 8, RAX);
        leave();
        end();
    }

    // D's constructor as a base (its virtual base is made by the whole object's) and as a whole object.
    begin("_ZN1DC2Ev", false, 32);
    {
        const uint32_t pad = label();
        store(RBP, -8, RDI);
        store(RBP, -16, RSI);
        addi(RSI, 8);
        call("_ZN1LC2Ev");
        load(RDI, RBP, -8);
        addi(RDI, 16);
        load(RSI, RBP, -16);
        addi(RSI, 24);
        try_call("_ZN1RC2Ev", pad, 0);
        load(RDI, RBP, -8);
        load(RSI, RBP, -16);
        load(RAX, RSI, 0);
        store(RDI, 0, RAX);
        load(RCX, RAX, -24);
        add(RCX, RDI);
        load(RAX, RSI, 40);
        store(RCX, 0, RAX);
        load(RAX, RSI, 48);
        store(RDI, 16, RAX);
        movi(RAX, 4);
        store32(RDI, 28, RAX);
        leave();
        place(pad);
        store(RBP, -24, RAX);
        load(RDI, RBP, -8);
        load(RSI, RBP, -16);
        addi(RSI, 8);
        call("_ZN1LD2Ev");
        resume(-24);
    }
    end();
    begin("_ZN1DC1Ev", false, 32);
    {
        const uint32_t pad = label();
        store(RBP, -8, RDI);
        addi(RDI, 32);
        call("_ZN1VC2Ev");
        load(RDI, RBP, -8);
        address(RSI, "_ZTT1D");
        try_call("_ZN1DC2Ev", pad, 0);
        leave();
        place(pad);
        store(RBP, -24, RAX);
        load(RDI, RBP, -8);
        addi(RDI, 32);
        call("_ZN1VD2Ev");
        resume(-24);
    }
    end();
    begin("_ZN1DD2Ev", false, 16);
    store(RBP, -8, RDI);
    store(RBP, -16, RSI);
    load(RAX, RSI, 0);
    store(RDI, 0, RAX);
    load(RCX, RAX, -24);
    add(RCX, RDI);
    load(RAX, RSI, 40);
    store(RCX, 0, RAX);
    load(RAX, RSI, 48);
    store(RDI, 16, RAX);
    addi(RDI, 16);
    addi(RSI, 24);
    call("_ZN1RD2Ev");
    load(RDI, RBP, -8);
    load(RSI, RBP, -16);
    addi(RSI, 8);
    call("_ZN1LD2Ev");
    leave();
    end();
    begin("_ZN1DD1Ev", false, 16);
    store(RBP, -8, RDI);
    address(RSI, "_ZTT1D");
    call("_ZN1DD2Ev");
    load(RDI, RBP, -8);
    addi(RDI, 32);
    call("_ZN1VD2Ev");
    leave();
    end();
    begin("_ZN1DD0Ev", false, 16);
    store(RBP, -8, RDI);
    call("_ZN1DD1Ev");
    load(RDI, RBP, -8);
    movi(RSI, 48);
    call("_ZdlPvm");
    leave();
    end();

    // return v + l + r + d;
    begin("_ZN1D2vfEv", false, 0);
    load(RCX, RDI, 0);
    load(RCX, RCX, -24);
    add(RCX, RDI);
    load32(RAX, RCX, 8);
    op(WF_MOP_ADD_MEM, 2, RAX, RDI, 0, 0, 8);
    op(WF_MOP_ADD_MEM, 2, RAX, RDI, 0, 0, 24);
    op(WF_MOP_ADD_MEM, 2, RAX, RDI, 0, 0, 28);
    leave();
    end();
    begin("_ZN1D4selfEv", false, 0);
    mov(RAX, RDI);
    leave();
    end();

    // Thunks: by a constant, by the vtable, and with a result to adjust.
    static const char* const constant[2][2] = { { "_ZThn16_N1DD1Ev", "_ZN1DD1Ev" }, { "_ZThn16_N1DD0Ev", "_ZN1DD0Ev" } };
    static const struct { const char* name; int32_t slot; const char* to; } through[3] = {
        { "_ZTv0_n24_N1D2vfEv", -24, "_ZN1D2vfEv" }, { "_ZTv0_n32_N1DD1Ev", -32, "_ZN1DD1Ev" }, { "_ZTv0_n32_N1DD0Ev", -32, "_ZN1DD0Ev" },
    };
    for (uint32_t i = 0; i < 2; i += 1)
    {
        begin_bare(constant[i][0], false);
        addi(RDI, -16);
        jump_to(constant[i][1]);
        end();
    }
    for (uint32_t i = 0; i < 3; i += 1)
    {
        begin_bare(through[i].name, false);
        load(RAX, RDI, 0);
        op(WF_MOP_ADD_MEM, 3, RDI, RAX, 0, 0, through[i].slot);
        jump_to(through[i].to);
        end();
    }
    begin("_ZTchn16_h16_N1D4selfEv", false, 0);
    {
        const uint32_t null = label();
        addi(RDI, -16);
        call("_ZN1D4selfEv");
        test(RAX, RAX);
        jcc(WF_CC_E, null);
        addi(RAX, 16);
        place(null);
        leave();
    }
    end();
    begin("_Z10ours_new_dv", false, 32);
    {
        const uint32_t pad = label();
        movi(RDI, 48);
        call("_Znwm");
        store(RBP, -8, RAX);
        mov(RDI, RAX);
        try_call("_ZN1DC1Ev", pad, 0);
        load(RAX, RBP, -8);
        leave();
        place(pad);
        store(RBP, -24, RAX);
        load(RDI, RBP, -8);
        movi(RSI, 48);
        call("_ZdlPvm");
        resume(-24);
    }
    end();
}

static void calls(void)
{
    // return (m->*p)(x);  p in rsi and rdx
    begin("_Z16ours_call_memberP1MMS_FiiEi", false, 0);
    {
        const uint32_t direct = label();
        const uint32_t go = label();
        add(RDI, RDX);
        mov(RAX, RSI);
        andi(RAX, 1);
        test(RAX, RAX);
        jcc(WF_CC_E, direct);
        load(RAX, RDI, 0);
        add(RAX, RSI);
        load(RAX, RAX, -1);
        jump(go);
        place(direct);
        mov(RAX, RSI);
        place(go);
        mov32(RSI, RCX);
        call_reg(RAX);
        leave();
    }
    end();
    // return virt ? &M::virt : &M::plain;  in rax and rdx
    begin("_Z16ours_make_memberb", false, 0);
    {
        const uint32_t plain = label();
        movi(RDX, 0);
        cmpi32(RDI, 0);
        jcc(WF_CC_E, plain);
        movi(RAX, 1);
        leave();
        place(plain);
        got(RAX, "_ZN1M5plainEi");
        leave();
    }
    end();

    // A class with a destructor of its own travels by address.
    begin("_Z16ours_make_uniquei", false, 16);
    store(RBP, -8, RDI);
    store32(RBP, -12, RSI);
    movi(RDI, 4);
    call("_Znwm");
    load32(RCX, RBP, -12);
    store32(RAX, 0, RCX);
    load(RCX, RBP, -8);
    store(RCX, 0, RAX);
    mov(RAX, RCX);
    leave();
    end();
    begin("_Z16ours_take_uniqueSt10unique_ptrIiSt14default_deleteIiEE", false, 0);
    load(RAX, RDI, 0);
    load32(RAX, RAX, 0);
    leave();
    end();
    // return f(std::make_unique(v));  the caller destroys the argument, also when f throws
    begin("_Z16ours_pass_uniquePFiSt10unique_ptrIiSt14default_deleteIiEEEi", false, 48);
    {
        const uint32_t pad = label();
        store(RBP, -8, RDI);
        lea(RDI, RBP, -16);
        call("_Z16ours_make_uniquei");
        lea(RDI, RBP, -16);
        load(RAX, RBP, -8);
        try_call_reg(RAX, pad, 0);
        store32(RBP, -20, RAX);
        lea(RDI, RBP, -16);
        call("_Z10ours_freePv");
        load32(RAX, RBP, -20);
        leave();
        place(pad);
        store(RBP, -32, RAX);
        lea(RDI, RBP, -16);
        call("_Z10ours_freePv");
        resume(-32);
    }
    end();
    begin("_Z10ours_freePv", true, 0);
    {
        const uint32_t none = label();
        load(RDI, RDI, 0);
        test(RDI, RDI);
        jcc(WF_CC_E, none);
        movi(RSI, 4);
        call("_ZdlPvm");
        place(none);
        leave();
    }
    end();
}

int main(int argc, char** argv)
{
    int result = 2;
    if (argc == 2)
    {
        ob_init(4096, 65536);
        exceptions();
        sharing();
        classes();
        virtual_bases();
        calls();
        ob_take();
        alias("_ZN3DogC1Ei", "_ZN3DogC2Ei");
        alias("_ZN3DogD1Ev", "_ZN3DogD2Ev");
        ob_finish(argv[1]);
        result = 0;
    }
    return result;
}
