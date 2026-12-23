// buster#6135, X0.4: computes the Itanium C++ ABI's layout of each class that shapes.cpp lists, from the shapes alone, and
// compares sizes, alignments, primary bases and every offset with clang's. usage: layout SHAPES...
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Base Base;
struct Base
{
    int cls;
    bool is_virtual;
    int64_t offset;
};

typedef struct Member Member;
struct Member
{
    int cls;
    int64_t size; // bytes
    int64_t align;
    int64_t count;
    int bits;
    bool overlapping; // [[no_unique_address]]
    int64_t asked;
    bool packed;
    bool unnamed;
    int64_t offset; // bits
};

typedef struct Class Class;
struct Class
{
    char* name;
    Base* bases;
    Member* members;
    Base* virtuals; // every virtual base, in the order of the inheritance graph
    int base_count;
    int member_count;
    int virtual_count;
    bool is_union;
    bool dynamic;
    bool pod;
    bool packed;
    int64_t max_align;
    int64_t asked;
    bool empty;
    int64_t size, dsize, nvsize, align, nvalign;
    int primary;
    bool primary_virtual;
    bool own_vptr;
};

static Class* classes;
static int class_count;

static int64_t round_up(int64_t v, int64_t a)
{
    return (v + a - 1) / a * a;
}

// The empty classes placed so far, by offset: two of one type can't share an address.
typedef struct Spot Spot;
struct Spot
{
    int64_t offset;
    int cls;
};
static Spot spots[1 << 16];
static int spot_count;
static int64_t spot_limit; // no empty class can lie behind this

static bool walk(int cls, int64_t at, bool most_derived, bool add);

static bool visit(int cls, int64_t at, bool add)
{
    bool clear = true;
    if (classes[cls].empty)
    {
        if (add)
        {
            spots[spot_count].offset = at;
            spots[spot_count].cls = cls;
            spot_count += spot_count < (1 << 16) - 1;
        }
        else
        {
            for (int i = 0; clear && i < spot_count; i += 1)
            {
                clear = spots[i].offset != at || spots[i].cls != cls;
            }
        }
    }
    return clear;
}

// The empty classes inside CLS at AT: adds them, or tells whether none is there already.
static bool walk(int cls, int64_t at, bool most_derived, bool add)
{
    const Class* const c = &classes[cls];
    bool clear = at >= spot_limit ? true : visit(cls, at, add);
    for (int i = 0; clear && at < spot_limit && i < c->base_count; i += 1)
    {
        clear = c->bases[i].is_virtual ? true : walk(c->bases[i].cls, at + c->bases[i].offset, false, add);
    }
    for (int i = 0; clear && at < spot_limit && most_derived && i < c->virtual_count; i += 1)
    {
        clear = walk(c->virtuals[i].cls, at + c->virtuals[i].offset, false, add);
    }
    for (int i = 0; clear && at < spot_limit && i < c->member_count; i += 1)
    {
        const Member* const m = &c->members[i];
        for (int64_t k = 0; clear && m->bits < 0 && m->cls >= 0 && k < m->count; k += 1)
        {
            const int64_t to = at + m->offset / 8 + k * classes[m->cls].size;
            clear = to >= spot_limit ? true : walk(m->cls, to, true, add);
        }
    }
    return clear;
}

static bool walk_member(const Member* m, int64_t at, bool add)
{
    bool clear = true;
    for (int64_t k = 0; clear && m->cls >= 0 && k < m->count; k += 1)
    {
        const int64_t to = at + k * classes[m->cls].size;
        clear = to >= spot_limit ? true : walk(m->cls, to, true, add);
    }
    return clear;
}

static bool nearly_empty(int cls)
{
    // Its only data is a vtable pointer.
    const Class* const c = &classes[cls];
    bool result = c->dynamic && c->virtual_count >= 0;
    for (int i = 0; result && i < c->member_count; i += 1)
    {
        const Member* const m = &c->members[i];
        result = (m->bits == 0) || (m->overlapping && m->cls >= 0 && classes[m->cls].empty);
    }
    bool found = false;
    for (int i = 0; result && i < c->base_count; i += 1)
    {
        const Class* const b = &classes[c->bases[i].cls];
        if (!b->empty)
        {
            result = !c->bases[i].is_virtual ? nearly_empty(c->bases[i].cls) && !found : nearly_empty(c->bases[i].cls);
            found = true;
        }
    }
    return result && c->nvsize == 8;
}

static void collect_virtuals(Class* into, int cls)
{
    const Class* const c = &classes[cls];
    for (int i = 0; i < c->base_count; i += 1)
    {
        if (c->bases[i].is_virtual)
        {
            bool have = false;
            for (int k = 0; k < into->virtual_count; k += 1)
            {
                have = have || into->virtuals[k].cls == c->bases[i].cls;
            }
            if (!have)
            {
                into->virtuals[into->virtual_count++] = (Base){ .cls = c->bases[i].cls, .is_virtual = true, .offset = -1 };
            }
        }
        collect_virtuals(into, c->bases[i].cls);
    }
}

// The virtual bases that are the primary base of something below CLS.
static bool is_indirect_primary(int cls, int candidate)
{
    const Class* const c = &classes[cls];
    bool result = false;
    for (int i = 0; !result && i < c->base_count; i += 1)
    {
        const Class* const b = &classes[c->bases[i].cls];
        result = (b->primary_virtual && b->primary == candidate) || is_indirect_primary(c->bases[i].cls, candidate);
    }
    return result;
}

// The first nearly empty virtual base in the inheritance graph's order: one that isn't a primary base already, or else any.
static void virtual_primary(int root, int cls, int* first, int* any)
{
    const Class* const c = &classes[cls];
    for (int i = 0; *first < 0 && i < c->base_count; i += 1)
    {
        const int b = c->bases[i].cls;
        if (c->bases[i].is_virtual && nearly_empty(b))
        {
            if (!is_indirect_primary(root, b))
            {
                *first = b;
            }
            *any = *any < 0 ? b : *any;
        }
        if (*first < 0 && classes[b].virtual_count > 0)
        {
            virtual_primary(root, b, first, any);
        }
    }
}

static int64_t largest_empty(const Class* c)
{
    // No conflict is possible behind the largest empty class inside.
    int64_t result = 0;
    for (int i = 0; i < c->base_count; i += 1)
    {
        const Class* const b = &classes[c->bases[i].cls];
        const int64_t inside = largest_empty(b);
        result = b->empty && b->size > result ? b->size : result;
        result = inside > result ? inside : result;
    }
    for (int i = 0; i < c->member_count; i += 1)
    {
        if (c->members[i].cls >= 0)
        {
            const Class* const b = &classes[c->members[i].cls];
            const int64_t inside = largest_empty(b);
            result = b->empty && b->size > result ? b->size : result;
            result = inside > result ? inside : result;
        }
    }
    return result;
}

typedef struct Building Building;
struct Building
{
    int64_t size;  // bytes
    int64_t bits;  // the data's size, in bits
    int64_t align;
    int unfilled;  // bits left in the last byte
};

static int64_t place_base(Building* b, int cls, int64_t nvsize, int64_t align)
{
    const Class* const c = &classes[cls];
    int64_t at;
    if (c->empty)
    {
        at = 0;
        if (!walk(cls, 0, false, false))
        {
            at = round_up((b->bits + 7) / 8, align);
            while (!walk(cls, at, false, false))
            {
                at += align;
            }
        }
        walk(cls, at, false, true);
        b->size = at + c->size > b->size ? at + c->size : b->size;
    }
    else
    {
        at = round_up((b->bits + 7) / 8, align);
        while (!walk(cls, at, false, false))
        {
            at += align;
        }
        walk(cls, at, false, true);
        b->bits = (at + nvsize) * 8;
        b->size = at + nvsize > b->size ? at + nvsize : b->size;
    }
    b->unfilled = 0;
    b->align = align > b->align ? align : b->align;
    return at;
}

// A class whose virtual base is a primary base below: the base lies where the class that owns it lies.
static void place_primaries(Class* c, int cls, int64_t at)
{
    const Class* const d = &classes[cls];
    if (d->primary >= 0 && d->primary_virtual)
    {
        for (int i = 0; i < c->virtual_count; i += 1)
        {
            if (c->virtuals[i].cls == d->primary && c->virtuals[i].offset < 0)
            {
                c->virtuals[i].offset = at;
            }
        }
    }
    for (int i = 0; i < d->base_count; i += 1)
    {
        if (!d->bases[i].is_virtual)
        {
            place_primaries(c, d->bases[i].cls, at + d->bases[i].offset);
        }
    }
}

static void place_virtuals(Building* b, Class* c, int cls)
{
    const Class* const d = &classes[cls];
    for (int i = 0; i < d->base_count; i += 1)
    {
        const int v = d->bases[i].cls;
        if (d->bases[i].is_virtual)
        {
            for (int k = 0; k < c->virtual_count; k += 1)
            {
                if (c->virtuals[k].cls == v && c->virtuals[k].offset < 0)
                {
                    c->virtuals[k].offset = place_base(b, v, classes[v].nvsize, classes[v].nvalign);
                    place_primaries(c, v, c->virtuals[k].offset);
                }
            }
        }
        if (classes[v].virtual_count > 0)
        {
            place_virtuals(b, c, v);
        }
    }
}

static void place_member(Building* b, const Class* c, Member* m)
{
    int64_t align = m->cls >= 0 ? classes[m->cls].align : m->align;
    const int64_t size = m->cls >= 0 ? classes[m->cls].size : m->size;
    const bool packed = c->packed || m->packed;
    if (m->bits >= 0)
    {
        // A bit-field lies in a unit of its type, or behind it when it is wider than the type.
        const int64_t unit = size * 8;
        int64_t bit_align = align * 8;
        int64_t at = c->is_union ? 0 : b->bits - b->unfilled;
        if (packed)
        {
            bit_align = 1;
        }
        bit_align = m->asked * 8 > bit_align ? m->asked * 8 : bit_align;
        if (c->max_align != 0 && bit_align > c->max_align * 8)
        {
            bit_align = c->max_align * 8;
        }
        if (m->bits > unit)
        {
            at = round_up(c->is_union ? 0 : b->bits, unit);
        }
        else if (m->bits == 0)
        {
            at = round_up(at, align * 8);
        }
        else if (m->asked != 0 || (!packed && (at & (bit_align - 1)) + m->bits > unit))
        {
            at = round_up(at, bit_align);
        }
        else if (packed && c->max_align != 0 && (at & (bit_align - 1)) + m->bits > unit)
        {
            at = round_up(at, bit_align);
        }
        m->offset = at;
        if (c->is_union)
        {
            const int64_t bits = round_up(m->bits, 8);
            b->bits = bits > b->bits ? bits : b->bits;
        }
        else
        {
            const int64_t end = at + m->bits;
            b->bits = round_up(end, 8);
            b->unfilled = (int)(b->bits - end);
        }
        b->size = b->bits / 8 > b->size ? b->bits / 8 : b->size;
        if (!m->unnamed)
        {
            const int64_t bytes = bit_align / 8 > 0 ? bit_align / 8 : 1;
            b->align = bytes > b->align ? bytes : b->align;
        }
    }
    else
    {
        const bool overlapping_empty = m->overlapping && m->cls >= 0 && classes[m->cls].empty;
        align = packed ? 1 : align;
        align = m->asked > align ? m->asked : align;
        align = c->max_align != 0 && align > c->max_align ? c->max_align : align;
        int64_t effective = m->count * size;
        if (m->overlapping && m->cls >= 0)
        {
            const Class* const t = &classes[m->cls];
            effective = t->nvsize > t->dsize ? t->nvsize : t->dsize;
        }
        int64_t at = c->is_union || overlapping_empty ? 0 : round_up((b->bits + 7) / 8, align);
        while (!walk_member(m, at, false))
        {
            at = at == 0 && overlapping_empty && (b->bits + 7) / 8 != 0 ? round_up((b->bits + 7) / 8, align) : at + align;
        }
        walk_member(m, at, true);
        m->offset = at * 8;
        if (overlapping_empty)
        {
            b->size = at + size > b->size ? at + size : b->size;
        }
        else if (c->is_union)
        {
            b->bits = effective * 8 > b->bits ? effective * 8 : b->bits;
        }
        else
        {
            b->bits = (at + effective) * 8;
        }
        b->size = b->bits / 8 > b->size ? b->bits / 8 : b->size;
        b->size = !c->is_union && at + m->count * size > b->size && m->overlapping ? at + m->count * size : b->size;
        b->unfilled = 0;
        b->align = align > b->align ? align : b->align;
    }
}

static void layout(int id)
{
    Class* const c = &classes[id];
    Building b = { .align = 1 };
    int any = -1;
    c->primary = -1;
    c->virtuals = (Base*)calloc(64, sizeof(Base));
    collect_virtuals(c, id);
    spot_count = 0;
    spot_limit = largest_empty(c);
    spot_limit = c->empty && spot_limit < 1 ? 1 : spot_limit;
    if (c->dynamic)
    {
        for (int i = 0; c->primary < 0 && i < c->base_count; i += 1)
        {
            c->primary = !c->bases[i].is_virtual && classes[c->bases[i].cls].dynamic ? c->bases[i].cls : -1;
        }
        if (c->primary < 0)
        {
            virtual_primary(id, id, &c->primary, &any);
            c->primary = c->primary < 0 ? any : c->primary;
            c->primary_virtual = c->primary >= 0;
        }
        if (c->primary >= 0)
        {
            const Class* const p = &classes[c->primary];
            const int64_t at = place_base(&b, c->primary, p->nvsize, p->nvalign);
            if (c->primary_virtual)
            {
                for (int i = 0; i < c->virtual_count; i += 1)
                {
                    c->virtuals[i].offset = c->virtuals[i].cls == c->primary ? at : c->virtuals[i].offset;
                }
            }
            place_primaries(c, c->primary, at);
        }
        else
        {
            c->own_vptr = true;
            b = (Building){ .size = 8, .bits = 64, .align = 8 };
        }
    }
    for (int i = 0; i < c->base_count; i += 1)
    {
        const int d = c->bases[i].cls;
        if (c->bases[i].is_virtual)
        {
            c->bases[i].offset = -1;
        }
        else
        {
            c->bases[i].offset = d == c->primary && !c->primary_virtual ? 0 : place_base(&b, d, classes[d].nvsize, classes[d].nvalign);
            place_primaries(c, d, c->bases[i].offset);
        }
    }
    for (int i = 0; i < c->member_count; i += 1)
    {
        place_member(&b, c, &c->members[i]);
    }
    c->nvsize = (b.bits + 7) / 8 > b.size ? (b.bits + 7) / 8 : b.size;
    c->nvalign = b.align;
    const int64_t data = b.bits;
    b.bits = data;
    place_virtuals(&b, c, id);
    b.align = c->asked > b.align ? c->asked : b.align;
    if (c->asked > c->nvalign)
    {
        c->nvalign = c->asked;
    }
    c->align = b.align;
    c->dsize = (b.bits + 7) / 8;
    b.size = b.size == 0 ? 1 : b.size;
    c->size = round_up(b.size, c->align);
    c->size = c->is_union && c->member_count == 0 ? c->align : c->size;
    if (c->pod)
    {
        c->dsize = c->size;
        c->nvsize = c->size;
    }
}

int main(int argc, char** argv)
{
    uint64_t total = 0;
    uint64_t wrong = 0;
    for (int a = 1; a < argc; a += 1)
    {
        FILE* const f = fopen(argv[a], "r");
        static char line[1 << 20];
        uint64_t bad = 0;
        uint64_t fields = 0;
        uint64_t with[6] = { 0 }; // bases, virtual bases, empty bases, overlapping members, bit-fields, unions
        Class* c = NULL;
        bool ok = true;
        if (f == NULL)
        {
            perror(argv[a]);
            return 2;
        }
        free(classes);
        classes = (Class*)calloc(1 << 16, sizeof(Class));
        class_count = 0;
        while (fgets(line, sizeof(line), f) != NULL)
        {
            char* at = line + 2;
            if (line[0] == 'R')
            {
                int id, is_union, dynamic, pod, packed, empty, n = 0;
                long long max_align, asked;
                sscanf(at, "%d %d %d %d %d %lld %lld %d %n", &id, &is_union, &dynamic, &pod, &packed, &max_align, &asked, &empty, &n);
                at[strcspn(at, "\n")] = '\0';
                c = &classes[id];
                *c = (Class){ .name = strdup(at + n), .bases = NULL, .members = NULL, .is_union = is_union, .dynamic = dynamic, .pod = pod,
                              .packed = packed, .max_align = max_align, .asked = asked, .empty = empty };
                class_count += 1;
            }
            else if (line[0] == 'B')
            {
                int cls, is_virtual;
                sscanf(at, "%d %d", &cls, &is_virtual);
                c->bases = (Base*)realloc(c->bases, sizeof(Base) * (size_t)(c->base_count + 1));
                c->bases[c->base_count++] = (Base){ .cls = cls, .is_virtual = is_virtual };
            }
            else if (line[0] == 'F')
            {
                Member m = { 0 };
                long long size, count;
                unsigned align, asked;
                int overlapping, packed, unnamed;
                sscanf(at, "%d %lld %u %lld %d %d %u %d %d", &m.cls, &size, &align, &count, &m.bits, &overlapping, &asked, &packed, &unnamed);
                m.size = size / 8;
                m.align = align / 8;
                m.count = count;
                m.asked = asked;
                m.overlapping = overlapping;
                m.packed = packed;
                m.unnamed = unnamed;
                c->members = (Member*)realloc(c->members, sizeof(Member) * (size_t)(c->member_count + 1));
                c->members[c->member_count++] = m;
            }
            else if (line[0] == 'L')
            {
                long long size, dsize, nvsize, align, nvalign;
                int primary, primary_virtual, own;
                sscanf(at, "%lld %lld %lld %lld %lld %d %d %d", &size, &dsize, &nvsize, &align, &nvalign, &primary, &primary_virtual, &own);
                layout((int)(c - classes));
                ok = c->size == size && c->dsize == dsize && c->nvsize == nvsize && c->align == align && c->nvalign == nvalign && c->primary == primary &&
                     (primary < 0 || c->primary_virtual == (primary_virtual != 0)) && c->own_vptr == (own != 0);
                if (!ok)
                {
                    printf("  %s %d: size %lld %lld, data %lld %lld, without virtual bases %lld %lld, align %lld %lld, %lld %lld, primary %d %d, own vptr %d %d (ours, clang's)\n", c->name, (int)(c - classes),
                           (long long)c->size, size, (long long)c->dsize, dsize, (long long)c->nvsize, nvsize, (long long)c->align, align, (long long)c->nvalign, nvalign, c->primary, primary, c->own_vptr, own);
                }
                for (int i = 0; i < c->base_count; i += 1)
                {
                    with[0] += i == 0;
                    with[2] += !c->bases[i].is_virtual && classes[c->bases[i].cls].empty;
                }
                with[1] += c->virtual_count != 0;
                with[5] += c->is_union;
                for (int i = 0; i < c->member_count; i += 1)
                {
                    with[3] += c->members[i].overlapping;
                    with[4] += c->members[i].bits >= 0;
                }
            }
            else if (line[0] == 'O')
            {
                const char kind = at[0];
                char* p = at + 1;
                for (int i = 0; *p != '\n' && *p != '\0'; i += 1)
                {
                    long long v = strtoll(p, &p, 10);
                    int64_t mine = 0;
                    if (kind == 'v')
                    {
                        const int cls = (int)v;
                        v = strtoll(p + 1, &p, 10);
                        for (int k = 0; k < c->virtual_count; k += 1)
                        {
                            mine = c->virtuals[k].cls == cls ? c->virtuals[k].offset : mine;
                        }
                    }
                    else
                    {
                        mine = kind == 'b' ? c->bases[i].offset : c->members[i].offset;
                    }
                    fields += 1;
                    if (mine != v)
                    {
                        printf("  %s %d: %s %d at %lld, clang %lld\n", c->name, (int)(c - classes), kind == 'b' ? "base" : kind == 'v' ? "virtual base" : "member", i, (long long)mine, v);
                        ok = false;
                    }
                }
                bad += kind == 'f' && !ok;
            }
        }
        fclose(f);
        const char* const slash = strrchr(argv[a], '/');
        printf("%s\t%d\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n", slash != NULL ? slash + 1 : argv[a], class_count, (unsigned long long)fields, (unsigned long long)bad, (unsigned long long)with[0],
               (unsigned long long)with[1], (unsigned long long)with[2], (unsigned long long)with[3], (unsigned long long)with[4], (unsigned long long)with[5]);
        total += (uint64_t)class_count;
        wrong += bad;
    }
    fprintf(stderr, "%llu classes, %llu wrong\n", (unsigned long long)total, (unsigned long long)wrong);
    return wrong != 0;
}
