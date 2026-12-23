// buster#6135, X0.5: what it costs to pause the reader. The same bodies and the same instances are read either apart, one
// after the other, or with an instance in the middle of a body: at every so many lookups the reader puts its state away,
// makes the next instance, and goes on where it was. The difference, over the number of pauses, is the cost of one.
//
//   read pause TAPE KEY classes|functions|copies apart|nested [digest]
//
// classes: class instances, in template definitions and plain bodies. functions: function instances, in plain bodies.
// copies: every second class instance in the middle of the one before it, or behind it. X0_BATCH: instances a pause.

static Instances paused_work;
static u32 pause_next;
static u32 pause_every;
static bool pause_classes;
static u32 nested_out;  // the entries of what is read in between have a place of their own
static u64 nested_tokens;
static u32 levels;
static u64* pause_digests;
static u32* pause_lookups;
static u32 pause_batch = 1;
static u32 pauses;

static void digest_instance(u32 i, u32 first, u32 member, bool cls)
{
    u64 h = 1469598103934665603u;
    for (u32 j = cls ? out_count : first; j < out_count; j += 1)
    {
        const bool named = (out_op[j] & 0x7fu) == O_NAME || (out_op[j] & 0x7fu) == O_MEMBER || (out_op[j] & 0x7fu) == O_DECLARE;
        const u32 arg = named && out_arg[j] < decl_count ? decls[out_arg[j]].pos : out_arg[j];
        h = (h ^ out_op[j]) * 1099511628211u;
        h = (h ^ type_digest(out_type[j])) * 1099511628211u;
        h = (h ^ arg) * 1099511628211u;
    }
    // Behind a copied class's own members are those of one that was made in the middle of it.
    const u32 end = METHOD != METHOD_TAPE ? member_count : cls ? member + class_bodies[paused_work.row[i].at].members : made_count;
    const u32* const list = METHOD == METHOD_TAPE ? made_types : member_types;
    for (u32 j = member; j < end; j += 1)
    {
        h = (h ^ type_digest(list[j])) * 1099511628211u;
    }
    pause_digests[i] = h;
}

static void make_instance(u32 i)
{
    const Instance x = paused_work.row[i];
    const u32 first = out_count;
    const u32 member = METHOD == METHOD_TAPE ? made_count : member_count;
    if (x.cls && METHOD == METHOD_TAPE)
    {
        const ClassBody* const c = &class_bodies[x.at];
        const Args a = { .base = made_up + 5u * i, .self = made_up + 5u * i + 4u, .cls = c->decl, .depth = scopes[c->parent].depth, .same = same_arguments };
        copy_members(c, &a);
        nested_tokens += class_tokens(c);
    }
    else if (x.cls)
    {
        const ClassBody c = class_bodies[x.at];
        reread_class(&c);
        nested_tokens += class_tokens(&c);
    }
    else
    {
        const Body b = bodies[x.at];
        if (METHOD == METHOD_TAPE)
        {
            const Args a = { .base = made_up + 5u * i, .self = made_up + 5u * i + 4u, .cls = b.cls, .depth = UINT16_MAX, .same = same_arguments };
            copy_entries(&b, &a);
        }
        else
        {
            read_body(&b);
        }
        nested_tokens += b.end + 1u - b.begin;
    }
    if (UNLIKELY(pause_digests != NULL))
    {
        digest_instance(i, first, member, x.cls);
    }
}

static __attribute__((noinline)) void pause_reader(void)
{
    pause_left = UINT32_MAX;
    if (pause_next < paused_work.count)
    {
        // What the reader is in the middle of.
        const struct { u32 p, done, angle, here, limit, class_name, block, this_type, level, out_count, lambda_depth; u8 k; bool muted, body_waits, rereading, writing; } was = {
            p, done, angle, here, limit, class_name, block, this_type, level, out_count, lambda_depth, k, muted, body_waits, rereading, writing,
        };
        levels += 1;
        level = levels;
        out_count = nested_out;
        angle = 0;
        block = 0;
        muted = false;
        writing = true;
        pauses += 1;
        for (u32 i = 0; i < pause_batch && pause_next < paused_work.count; i += 1)
        {
            pause_next += 1;
            make_instance(pause_next - 1u);
        }
        nested_out = out_count;
        p = was.p;
        k = was.k;
        done = was.done;
        angle = was.angle;
        here = was.here;
        limit = was.limit;
        class_name = was.class_name;
        block = was.block;
        this_type = was.this_type;
        level = was.level;
        out_count = was.out_count;
        lambda_depth = was.lambda_depth;
        muted = was.muted;
        body_waits = was.body_waits;
        rereading = was.rereading;
        writing = was.writing;
        pause_left = pause_every;
    }
}

static __attribute__((noinline)) void pause_copy(void)
{
    pause_member = UINT32_MAX;
    pauses += 1;
    pause_next += 1;
    make_instance(pause_next - 1u);
}

// Every second instance in the middle of the one before it, or behind it.
static int time_copies(bool nested, bool digest)
{
    x0_open_counters();
    const X0Counts a = x0_now();
    while (pause_next + 1u < paused_work.count)
    {
        const u32 i = pause_next;
        pause_next += 1;
        pause_member = nested ? class_bodies[paused_work.row[i].at].members / 2u : UINT32_MAX;
        make_instance(i);
        if (pause_next == i + 1u)
        {
            // Apart, or a class without members.
            pause_member = UINT32_MAX;
            pause_next += 1;
            make_instance(i + 1u);
        }
    }
    const X0Counts b = x0_now();
    for (u32 i = 0; digest && i < pause_next; i += 1)
    {
        printf("I %u %016llx\n", i, (unsigned long long)pause_digests[i]);
    }
    if (!digest)
    {
        x0_print("all", nested_tokens, a, b);
        printf("counts\ttokens=0\tinstance_tokens=%llu\tinstances=%u\tpauses=%u\tevery=0\trefused=%u\trunning=%.2f\n", (unsigned long long)nested_tokens, pause_next, pauses, refused, x0_share());
    }
    return 0;
}

// Counts the lookups that each kind of body makes, in a child process, so that the timed one learns nothing.
static void count_lookups(void)
{
    pause_lookups = (u32*)mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    const pid_t child = fork();
    if (child == 0)
    {
        read_unit();
        const u32 before = lookups;
        read_bodies(true);
        const u32 middle = lookups;
        read_bodies(false);
        pause_lookups[0] = middle - before;
        pause_lookups[1] = lookups - middle;
        _exit(0);
    }
    int status = 0;
    waitpid(child, &status, 0);
}

static int time_pauses(int argc, char** argv)
{
    int result = 2;
    if (argc >= 3)
    {
        const bool copies = strcmp(argv[1], "copies") == 0;
        pause_classes = copies || strcmp(argv[1], "classes") == 0;
        pause_batch = getenv("X0_BATCH") != NULL ? (u32)atoi(getenv("X0_BATCH")) : 1u;
        const bool nested = strcmp(argv[2], "nested") == 0;
        const bool digest = argc > 3 && strcmp(argv[3], "digest") == 0;
        find_bad_bodies();
        count_lookups();
        read_unit();
        if (!pause_classes)
        {
            read_bodies(true);
        }
        const Instances all = read_instances(argv[0], NULL, 0);
        paused_work = (Instances){ .row = (Instance*)malloc(sizeof(Instance) * (all.count + 1u)) };
        for (u32 i = 0; i < all.count; i += 1)
        {
            if (all.row[i].cls == pause_classes)
            {
                paused_work.row[paused_work.count++] = all.row[i];
            }
        }
        if (METHOD == METHOD_TAPE)
        {
            make_arguments(paused_work.count);
            same_arguments = digest;
        }
        pause_digests = digest ? (u64*)calloc(paused_work.count + 1u, 8u) : NULL;
        if (copies)
        {
            return METHOD == METHOD_TAPE ? time_copies(nested, digest) : 2;
        }
        const u32 hosts = pause_classes ? pause_lookups[0] + pause_lookups[1] : pause_lookups[1];
        pause_every = hosts / (paused_work.count / pause_batch + 1u);
        nested_out = 1u << 20;
        const u32 first_entry = out_count;
        x0_open_counters();
        const X0Counts a = x0_now();
        pause_left = nested && pause_every != 0 ? pause_every : UINT32_MAX;
        u64 tokens = pause_classes ? read_bodies(true) : 0;
        tokens += read_bodies(false);
        pause_left = UINT32_MAX;
        const X0Counts b = x0_now();
        const u32 host_end = out_count;
        out_count = nested_out;
        while (pause_next < paused_work.count)
        {
            // Its own level here too, so that both orders do the same work.
            levels += 1;
            level = levels;
            const u32 i = pause_next;
            pause_next += 1;
            make_instance(i);
        }
        const X0Counts c = x0_now();
        if (digest)
        {
            for (u32 i = 0; i < paused_work.count; i += 1)
            {
                printf("I %u %016llx\n", i, (unsigned long long)pause_digests[i]);
            }
            u64 h = 1469598103934665603u;
            for (u32 j = first_entry; j < host_end; j += 1)
            {
                const bool named = (out_op[j] & 0x7fu) == O_NAME || (out_op[j] & 0x7fu) == O_MEMBER || (out_op[j] & 0x7fu) == O_DECLARE;
                h = (h ^ out_op[j]) * 1099511628211u;
                h = (h ^ type_digest(out_type[j])) * 1099511628211u;
                h = (h ^ (named && out_arg[j] < decl_count ? decls[out_arg[j]].pos : out_arg[j])) * 1099511628211u;
            }
            printf("bodies %u entries %016llx\n", host_end - first_entry, (unsigned long long)h);
        }
        else
        {
            x0_print("all", tokens + nested_tokens, a, c);
            x0_print("bodies", tokens, a, b);
            printf("counts\ttokens=%llu\tinstance_tokens=%llu\tinstances=%u\tpauses=%u\tevery=%u\trefused=%u\trunning=%.2f\n", (unsigned long long)tokens, (unsigned long long)nested_tokens, paused_work.count,
                   pauses, pause_every, refused, x0_share());
        }
        result = 0;
    }
    return result;
}
