// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Executable specification of the extra proof. All examples are synthetic.
// Each distinct integer represents an exact identity, never a truncated hash.
// A trusted enumerator supplies the expectation independently of the records.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum
{
    W1,
    W2,
    V31,
    V32,
    MEMORY,
    THREAD,
    V33,
    V34,
    V35,
    ROWS
};
enum
{
    UNKNOWN,
    SUCCESS,
    FAILED,
    SKIPPED,
    CANCELLED,
    PENDING
};

typedef struct Run Run;
struct Run
{
    uint64_t repository;
    uint64_t workflow;
    uint64_t event;
    uint64_t base;
    uint64_t head;
    uint64_t commit;
    uint64_t tree;
    uint64_t run;
    uint64_t attempt;
};

typedef struct Proof Proof;
struct Proof
{
    Run run;
    unsigned row;
    uint64_t job;
    uint64_t assignment;
    uint64_t completed;
    uint64_t inventory;
    uint64_t inputs;
    uint64_t steps;
    uint64_t compiles;
    uint64_t comparison;
    // w1 reports its 27-bit AVX2 build set separately from its vector build.
    uint32_t secondary;
    uint64_t credited_job;
    unsigned job_status;
    unsigned step_status;
    unsigned result_status;
    bool authenticated;
};

typedef struct Plan Plan;
struct Plan
{
    Run context;
    unsigned count;
    Proof expected[ROWS];
    uint64_t comparison_start;
    bool complete_pages;
    bool eligible;
    bool existing_checks;
    bool policy;
    bool integration;
};

enum
{
    FULL = ((1u << 27) - 1) & ~((1u << 3) | (1u << 4) | (1u << 5)),
    SHARED = (1u << 2) | (((1u << 10) - 1) << 7) | (1u << 22),
    KEPT = FULL & ~SHARED
};

// A trusted record of the decision at step start. A final success cannot
// retroactively make an owner available when w1 chose its inventory.
typedef struct Choice Choice;
struct Choice
{
    Run run;
    uint64_t job;
    uint64_t assignment;
    uint64_t started;
    bool authenticated;
    bool omit;
    bool complete_pages;
    unsigned copies;
    Proof owner;
    uint64_t inputs;
    uint64_t slots;
    uint64_t available;
};

static const char* const names[] = { "w1", "w2", "v3-1", "v3-2", "m1", "t1", "v3-3", "v3-4", "v3-5" };

static bool same_run(Run a, Run b)
{
    return a.repository == b.repository && a.workflow == b.workflow && a.event == b.event &&
           a.base == b.base && a.head == b.head &&
           a.commit == b.commit && a.tree == b.tree && a.run == b.run && a.attempt == b.attempt;
}

static bool in_scope(const Plan* plan)
{
    const Run expected = plan->context;
    const unsigned needed = expected.event == 1 ? 4 : expected.event == 2 ? ROWS : 0;
    return needed && needed == plan->count && expected.repository == 1421805693 &&
           expected.base && expected.head && expected.workflow && expected.commit && expected.tree && expected.run && expected.attempt &&
           plan->complete_pages;
}

static bool matches(const Plan* plan, unsigned row, const Proof* record)
{
    const Proof* want = &plan->expected[row];
    const bool drawn = row == W1 || row == W2 || row == MEMORY || row == THREAD;
    return (row == W1 || (!record->secondary && !record->credited_job)) &&
           want->row == row && record->row == row && same_run(want->run, plan->context) &&
           same_run(record->run, plan->context) &&
           record->authenticated && record->job_status == SUCCESS && record->step_status == SUCCESS &&
           record->result_status == SUCCESS && record->job && record->job == want->job &&
           (record->assignment != 0) == drawn && record->assignment == want->assignment &&
           record->completed && record->completed == want->completed &&
           record->inventory && record->inventory == want->inventory &&
           record->inputs && record->inputs == want->inputs && record->steps && record->steps == want->steps &&
           record->compiles && record->compiles == want->compiles &&
           (record->comparison != 0) == (row == W1) && record->comparison == want->comparison;
}

// At step start, absence of an already valid owner means no omission.
// The final evidence check still applies whether or not work was omitted.
static bool may_omit(const Plan* plan, const Proof* owner, unsigned copies,
                     uint64_t local_inputs, uint64_t local_slots)
{
    return in_scope(plan) && plan->eligible && copies == 1 && owner && matches(plan, V32, owner) &&
           owner->inputs == local_inputs && owner->compiles == local_slots && local_slots == SHARED;
}

static bool for_this_step(const Plan* plan, const Choice* choice)
{
    const Proof* w1 = &plan->expected[W1];
    return choice && choice->authenticated && same_run(choice->run, plan->context) &&
           w1->row == W1 && same_run(w1->run, plan->context) &&
           choice->job && choice->job == w1->job && choice->assignment && choice->assignment == w1->assignment &&
           choice->started && choice->started == plan->comparison_start;
}

static bool ready(const Plan* plan, const Choice* choice)
{
    return for_this_step(plan, choice) && choice->complete_pages &&
           choice->owner.completed && choice->owner.completed <= choice->available &&
           choice->available < choice->started &&
           may_omit(plan, &choice->owner, choice->copies, choice->inputs, choice->slots);
}

static bool accepts(const Plan* plan, const Choice* choice, const Proof* observed, unsigned count)
{
    const unsigned needed = plan->count;
    bool valid = in_scope(plan) && for_this_step(plan, choice) && observed && count == needed &&
                 plan->existing_checks && plan->policy && plan->integration;
    bool seen[ROWS] = { false };
    for (unsigned i = 0; valid && i < count; i += 1)
    {
        const Proof* record = &observed[i];
        const unsigned row = record->row;
        valid = row < needed && !seen[row] && matches(plan, row, record) &&
                (row != W1 || record->completed > choice->started);
        if (valid && row == W1)
        {
            if (choice->omit)
            {
                valid = ready(plan, choice) &&
                        record->credited_job == choice->owner.job && record->secondary == KEPT &&
                        (record->secondary | choice->slots) == FULL && !(record->secondary & choice->slots);
            }
            else
            {
                valid = !record->credited_job && record->secondary == FULL;
            }
        }
        if (valid)
        {
            seen[row] = true;
            for (unsigned j = 0; j < i; j += 1)
            {
                valid = valid && record->job != observed[j].job;
            }
        }
    }
    for (unsigned r = 0; valid && r < needed; r += 1)
    {
        valid = seen[r];
    }
    return valid;
}

static void test(bool pass, const char* fault)
{
    if (!pass)
    {
        fprintf(stderr, "attempt control failed at %s\n", fault);
        exit(1);
    }
}

// Keep every other row, including the same-attempt owner, valid when testing a
// single fault. Exercise each case on both the full and reduced inventories.
static void check_results(const char* scope, Plan plan, Choice choice, Proof* observed)
{
    const unsigned count = plan.count;
    const char* mode = choice.omit ? "reduced" : "full";
    test(accepts(&plan, &choice, observed, count), "complete control before result mutations");
    test(!accepts(&plan, &choice, NULL, count), "all results absent");
    // Corroboration between an export and the expected job is insufficient
    // when the chronology itself is impossible.
    Plan premature = plan;
    premature.expected[W1].completed = choice.started;
    for (unsigned i = 0; i < count; i += 1)
    {
        if (observed[i].row == W1)
        {
            observed[i].completed = choice.started;
            test(!accepts(&premature, &choice, observed, count), "w1 already over at decision");
            observed[i].completed = plan.expected[W1].completed;
        }
    }
    for (unsigned i = 0; i < count; i += 1)
    {
        const Proof saved = observed[i];
        const char* name = names[saved.row];
        observed[i] = observed[count - 1];
        test(!accepts(&plan, &choice, observed, count - 1), "missing");
        observed[i] = observed[(i + 1) % count];
        test(!accepts(&plan, &choice, observed, count), "duplicate replacing a row");
        observed[i] = saved;
        observed[count] = saved;
        test(!accepts(&plan, &choice, observed, count + 1), "extra");
        for (unsigned status = UNKNOWN; status <= PENDING; status += 1)
        {
            if (status != SUCCESS)
            {
                observed[i].job_status = status;
                test(!accepts(&plan, &choice, observed, count), "job");
                observed[i] = saved;
                observed[i].step_status = status;
                test(!accepts(&plan, &choice, observed, count), "step hidden under a green job");
                observed[i] = saved;
                observed[i].result_status = status;
                test(!accepts(&plan, &choice, observed, count), "result hidden under a green step");
                observed[i] = saved;
            }
        }
        uint64_t* fields[] = {
            &observed[i].run.repository, &observed[i].run.workflow, &observed[i].run.event,
            &observed[i].run.base, &observed[i].run.head, &observed[i].run.commit, &observed[i].run.tree, &observed[i].run.run, &observed[i].run.attempt,
            &observed[i].job, &observed[i].assignment, &observed[i].completed,
            &observed[i].inventory, &observed[i].inputs,
            &observed[i].steps, &observed[i].compiles, &observed[i].comparison,
        };
        for (size_t j = 0; j < sizeof(fields) / sizeof(fields[0]); j += 1)
        {
            *fields[j] += 1;
            test(!accepts(&plan, &choice, observed, count), "wrong identity or incomplete manifest");
            observed[i] = saved;
        }
        observed[i].run.attempt = 0;
        test(!accepts(&plan, &choice, observed, count), "missing attempt");
        observed[i].run.attempt = 1;
        test(!accepts(&plan, &choice, observed, count), "stale success");
        observed[i] = saved;
        observed[i].row = count;
        test(!accepts(&plan, &choice, observed, count), "outside scope");
        observed[i] = saved;
        observed[i].authenticated = false;
        test(!accepts(&plan, &choice, observed, count), "untrusted");
        observed[i] = saved;
        printf("%s\t%s %s\tmissing, duplicate, extra, status, identity, manifest, "
               "absent or stale attempt, unknown, untrusted\treject\n", scope, mode, name);
    }
    bool* requirements[] = { &plan.complete_pages, &plan.existing_checks, &plan.policy, &plan.integration };
    for (size_t i = 0; i < sizeof(requirements) / sizeof(requirements[0]); i += 1)
    {
        *requirements[i] = false;
        test(!accepts(&plan, &choice, observed, count), "other required result");
        *requirements[i] = true;
    }
    for (unsigned i = 0; i < count; i += 1)
    {
        observed[i].run.attempt = 1;
    }
    test(!accepts(&plan, &choice, observed, count), "internally consistent but stale set");
    for (unsigned i = 0; i < count; i += 1)
    {
        observed[i].run.attempt = plan.context.attempt;
    }
    test(accepts(&plan, &choice, observed, count), "restored control after result mutations");
    printf("%s\t%s, all results absent, incomplete pages, existing check, either context, whole prior attempt\treject\n",
           scope, mode);
}

static void check_contract(bool candidate)
{
    const unsigned count = candidate ? ROWS : 4;
    const char* scope = candidate ? "merge_group" : "pull_request";
    const Run run = { 1421805693, 73, candidate ? 2 : 1, 200, 201, 202, 203, 7007, 2 };
    Plan plan = {
        .context = run,
        .count = count,
        .comparison_start = 401,
        .complete_pages = true,
        .eligible = true,
        .existing_checks = true,
        .policy = true,
        .integration = true,
    };
    Proof observed[ROWS + 1] = { 0 };
    for (unsigned i = 0; i < count; i += 1)
    {
        const bool drawn = i == W1 || i == W2 || i == MEMORY || i == THREAD;
        plan.expected[i] = (Proof){
            .run = run,
            .row = i,
            .job = 90 + i,
            .assignment = drawn ? 10 + i : 0,
            .completed = i == V32 ? 399 : 500 + i,
            .inventory = 60 + i,
            .inputs = 100 + i,
            .steps = 200 + i,
            .compiles = i == V32 ? SHARED : 300 + i,
            .comparison = i == W1 ? 9876 : 0,
            .secondary = i == W1 ? FULL : 0,
            .job_status = SUCCESS,
            .step_status = SUCCESS,
            .result_status = SUCCESS,
            .authenticated = true,
        };
        observed[count - 1 - i] = plan.expected[i];
    }
    const Choice choice = {
        .run = run,
        .job = plan.expected[W1].job,
        .assignment = plan.expected[W1].assignment,
        .started = plan.comparison_start,
        .authenticated = true,
    };
    test(accepts(&plan, &choice, observed, count), "complete, permuted");
    printf("%s\t%u required proof rows in reverse order\taccept\n", scope, count);
    Proof owner = plan.expected[V32];
    const uint64_t inputs = owner.inputs;
    const uint64_t slots = owner.compiles;
    test(may_omit(&plan, &owner, 1, inputs, slots), "valid owner ready");
    // Exercise both branches through the final result check.
    Proof* const w1 = &observed[count - 1 - W1];
    Proof* const final_owner = &observed[count - 1 - V32];
    const uint64_t credited = owner.job;
    test(!accepts(&plan, NULL, observed, count), "missing decision");
    plan.eligible = false;
    test(!may_omit(&plan, &owner, 1, inputs, slots), "ineligible run");
    test(accepts(&plan, &choice, observed, count), "full result on fallback");
    plan.eligible = true;
    Choice subset = choice;
    subset.omit = true;
    subset.complete_pages = true;
    subset.copies = 1;
    subset.owner = owner;
    subset.inputs = inputs;
    subset.slots = slots;
    subset.available = 400;
    test(!accepts(&plan, &subset, observed, count), "full observed under reduced decision");
    w1->secondary = KEPT;
    w1->credited_job = credited;
    test(!accepts(&plan, &choice, observed, count), "owner only ready at finish");
    test(accepts(&plan, &subset, observed, count), "complete reduced inventory");
    final_owner->run.attempt -= 1;
    test(!accepts(&plan, &subset, observed, count), "stale final owner");
    *final_owner = owner;
    final_owner->step_status = FAILED;
    test(!accepts(&plan, &subset, observed, count), "later failure");
    *final_owner = owner;
    w1->credited_job += 1;
    test(!accepts(&plan, &subset, observed, count), "different credited job");
    w1->credited_job = credited;
    Choice changed = subset;
    changed.available = 0;
    test(!ready(&plan, &changed) && !accepts(&plan, &changed, observed, count), "unknown readiness");
    changed.available = owner.completed - 1;
    test(!ready(&plan, &changed) && !accepts(&plan, &changed, observed, count), "delivery before job completion");
    changed.available = changed.started;
    test(!ready(&plan, &changed) && !accepts(&plan, &changed, observed, count), "tie");
    changed.available += 1;
    test(!ready(&plan, &changed) && !accepts(&plan, &changed, observed, count), "late delivery");
    // Even consistent job pages cannot prove delivery before a job ended.
    Plan late = plan;
    late.expected[V32].completed = plan.comparison_start + 1;
    changed = subset;
    changed.owner = late.expected[V32];
    *final_owner = changed.owner;
    test(!ready(&late, &changed) && !accepts(&late, &changed, observed, count), "owner only finished after decision");
    w1->secondary = FULL;
    w1->credited_job = 0;
    test(accepts(&late, &choice, observed, count), "late success allowed after full build");
    final_owner->result_status = FAILED;
    test(!accepts(&late, &choice, observed, count), "late failure after full build");
    *final_owner = owner;
    w1->secondary = KEPT;
    w1->credited_job = credited;
    plan.eligible = false;
    test(!accepts(&plan, &subset, observed, count), "unapproved reduction");
    plan.eligible = true;
    printf("%s\tfull build with valid late owner accepted, late failure or unapproved reduction rejected\tpass\n", scope);
    changed = subset;
    changed.owner.run.attempt -= 1;
    test(!accepts(&plan, &changed, observed, count), "stale owner at decision");
    changed = subset;
    changed.inputs += 1;
    test(!accepts(&plan, &changed, observed, count), "input disagreement at decision");
    changed = subset;
    changed.complete_pages = false;
    test(!accepts(&plan, &changed, observed, count), "incomplete pages at decision, complete at finish");
    changed = subset;
    changed.copies = 2;
    test(!accepts(&plan, &changed, observed, count), "duplicate at decision, unique at finish");
    changed.copies = 0;
    test(!accepts(&plan, &changed, observed, count), "absent at decision, present at finish");
    for (unsigned mode = 0; mode < 2; mode += 1)
    {
        const Choice selected = mode ? subset : choice;
        w1->secondary = mode ? KEPT : FULL;
        w1->credited_job = mode ? credited : 0;
        test(accepts(&plan, &selected, observed, count), "matching decision");
        changed = selected;
        changed.authenticated = false;
        test(!accepts(&plan, &changed, observed, count), "untrusted decision");
        changed = selected;
        changed.run.attempt -= 1;
        test(!accepts(&plan, &changed, observed, count), "stale decision");
        changed = selected;
        changed.job += 1;
        test(!accepts(&plan, &changed, observed, count), "wrong deciding job");
        changed = selected;
        changed.assignment += 1;
        test(!accepts(&plan, &changed, observed, count), "wrong holder");
        changed = selected;
        changed.started += 1;
        test(!accepts(&plan, &changed, observed, count), "decision after comparison started");
    }
    printf("%s\tuntrusted decision, wrong attempt, deciding job, holder or start in either mode, "
           "missing, duplicate or incomplete owner evidence at omission\treject\n", scope);
    for (unsigned i = 0; i < 27; i += 1)
    {
        w1->secondary = KEPT ^ (1u << i);
        w1->credited_job = credited;
        test(!accepts(&plan, &subset, observed, count), "reduced slot drift");
        w1->secondary = FULL ^ (1u << i);
        w1->credited_job = 0;
        test(!accepts(&plan, &choice, observed, count), "full slot drift");
    }
    *w1 = plan.expected[W1];
    test(accepts(&plan, &choice, observed, count), "unmodified fallback");
    printf("%s\tfull and reduced accepted only as selected, 27 single-bit changes on each refused, "
           "premature, late or stale proof, different owner or failed final result\treject\n", scope);
    test(!may_omit(&plan, NULL, 0, inputs, slots), "not ready");
    test(!may_omit(&plan, &owner, 1, inputs + 1, slots), "different local inputs");
    test(!may_omit(&plan, &owner, 1, inputs, slots + 1), "different local slot inventory");
    test(!may_omit(&plan, &plan.expected[V31], 1, inputs, slots), "different owner");
    test(!may_omit(&plan, &owner, 2, inputs, slots), "duplicate owners at step start");
    Plan incomplete = plan;
    incomplete.complete_pages = false;
    test(!may_omit(&incomplete, &owner, 1, inputs, slots), "missing page at step start");
    incomplete = plan;
    incomplete.count -= 1;
    test(!may_omit(&incomplete, &owner, 1, inputs, slots), "wrong scope at step start");
    incomplete = plan;
    incomplete.expected[V32].run.attempt -= 1;
    test(!may_omit(&incomplete, &owner, 1, inputs, slots), "stale expectation");
    test(!accepts(&incomplete, &choice, observed, count), "stale expectation");
    incomplete = plan;
    incomplete.expected[W1].run.attempt -= 1;
    test(!ready(&incomplete, &subset), "stale w1 expectation at step start");
    owner.run.attempt -= 1;
    test(!may_omit(&plan, &owner, 1, inputs, slots), "stale at step start");
    owner = plan.expected[V32];
    owner.result_status = FAILED;
    test(!may_omit(&plan, &owner, 1, inputs, slots), "failed at step start");
    owner = plan.expected[V32];
    owner.authenticated = false;
    test(!may_omit(&plan, &owner, 1, inputs, slots), "untrusted at step start");
    printf("%s\tno ready owner, duplicate owner, different inputs, slots or owner, incomplete pages, "
           "wrong scope, stale, failed, untrusted\tno omission\n", scope);
    check_results(scope, plan, choice, observed);
    w1->secondary = KEPT;
    w1->credited_job = credited;
    check_results(scope, plan, subset, observed);
}

int main(void)
{
    check_contract(false);
    check_contract(true);
    puts("attempt controls PASS");
    return 0;
}
