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
    uint64_t inventory;
    uint64_t inputs;
    uint64_t steps;
    uint64_t compiles;
    uint64_t comparison;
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
    bool complete_pages;
    bool existing_checks;
    bool policy;
    bool integration;
};

static const char* const names[] = { "w1", "w2", "v3-1", "v3-2", "m1", "t1", "v3-3", "v3-4", "v3-5" };

static bool same_run(Run a, Run b)
{
    return a.repository == b.repository && a.workflow == b.workflow && a.event == b.event &&
           a.commit == b.commit && a.tree == b.tree && a.run == b.run && a.attempt == b.attempt;
}

static bool in_scope(const Plan* plan)
{
    const Run expected = plan->context;
    const unsigned needed = expected.event == 1 ? 4 : expected.event == 2 ? ROWS : 0;
    return needed && needed == plan->count && expected.repository == 1421805693 &&
           expected.workflow && expected.commit && expected.tree && expected.run && expected.attempt &&
           plan->complete_pages;
}

static bool matches(const Plan* plan, unsigned row, const Proof* record)
{
    const Proof* want = &plan->expected[row];
    const bool drawn = row == W1 || row == W2 || row == MEMORY || row == THREAD;
    return want->row == row && record->row == row && same_run(want->run, plan->context) &&
           same_run(record->run, plan->context) &&
           record->authenticated && record->job_status == SUCCESS && record->step_status == SUCCESS &&
           record->result_status == SUCCESS && record->job && record->job == want->job &&
           (record->assignment != 0) == drawn && record->assignment == want->assignment &&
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
    return in_scope(plan) && copies == 1 && owner && matches(plan, V32, owner) &&
           owner->inputs == local_inputs && owner->compiles == local_slots;
}

static bool accepts(const Plan* plan, const Proof* observed, unsigned count)
{
    const unsigned needed = plan->count;
    bool valid = in_scope(plan) && count == needed && plan->existing_checks && plan->policy && plan->integration;
    bool seen[ROWS] = { false };
    for (unsigned i = 0; valid && i < count; i += 1)
    {
        const Proof* record = &observed[i];
        const unsigned row = record->row;
        valid = row < needed && !seen[row] && matches(plan, row, record);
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

static void check_contract(bool candidate)
{
    const unsigned count = candidate ? ROWS : 4;
    const char* scope = candidate ? "merge_group" : "pull_request";
    const Run run = { 1421805693, 73, candidate ? 2 : 1, 202, 203, 7007, 2 };
    Plan plan = {
        .context = run,
        .count = count,
        .complete_pages = true,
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
            .inventory = 60 + i,
            .inputs = 100 + i,
            .steps = 200 + i,
            .compiles = 300 + i,
            .comparison = i == W1 ? 9876 : 0,
            .job_status = SUCCESS,
            .step_status = SUCCESS,
            .result_status = SUCCESS,
            .authenticated = true,
        };
        observed[count - 1 - i] = plan.expected[i];
    }
    test(accepts(&plan, observed, count), "complete, permuted");
    printf("%s\t%u required proof rows in reverse order\taccept\n", scope, count);
    Proof owner = plan.expected[V32];
    const uint64_t inputs = owner.inputs;
    const uint64_t slots = owner.compiles;
    test(may_omit(&plan, &owner, 1, inputs, slots), "valid owner ready");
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
    test(!accepts(&incomplete, observed, count), "stale expectation");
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
    for (unsigned i = 0; i < count; i += 1)
    {
        const Proof saved = observed[i];
        const char* name = names[saved.row];
        observed[i] = observed[count - 1];
        test(!accepts(&plan, observed, count - 1), "missing");
        observed[i] = observed[(i + 1) % count];
        test(!accepts(&plan, observed, count), "duplicate replacing a row");
        observed[i] = saved;
        observed[count] = saved;
        test(!accepts(&plan, observed, count + 1), "extra");
        for (unsigned status = UNKNOWN; status <= PENDING; status += 1)
        {
            if (status != SUCCESS)
            {
                observed[i].job_status = status;
                test(!accepts(&plan, observed, count), "job");
                observed[i] = saved;
                observed[i].step_status = status;
                test(!accepts(&plan, observed, count), "step hidden under a green job");
                observed[i] = saved;
                observed[i].result_status = status;
                test(!accepts(&plan, observed, count), "result hidden under a green step");
                observed[i] = saved;
            }
        }
        uint64_t* fields[] = {
            &observed[i].run.repository, &observed[i].run.workflow, &observed[i].run.event,
            &observed[i].run.commit, &observed[i].run.tree, &observed[i].run.run, &observed[i].run.attempt,
            &observed[i].job, &observed[i].assignment, &observed[i].inventory, &observed[i].inputs,
            &observed[i].steps, &observed[i].compiles, &observed[i].comparison,
        };
        for (size_t j = 0; j < sizeof(fields) / sizeof(fields[0]); j += 1)
        {
            *fields[j] += 1;
            test(!accepts(&plan, observed, count), "wrong identity or incomplete manifest");
            observed[i] = saved;
        }
        observed[i].run.attempt = 1;
        test(!accepts(&plan, observed, count), "stale success");
        observed[i] = saved;
        observed[i].row = count;
        test(!accepts(&plan, observed, count), "outside scope");
        observed[i] = saved;
        observed[i].authenticated = false;
        test(!accepts(&plan, observed, count), "untrusted");
        observed[i] = saved;
        printf("%s\t%s\tmissing, duplicate, extra, status, identity, manifest, stale, unknown, untrusted\treject\n",
               scope, name);
    }
    bool* requirements[] = { &plan.complete_pages, &plan.existing_checks, &plan.policy, &plan.integration };
    for (size_t i = 0; i < sizeof(requirements) / sizeof(requirements[0]); i += 1)
    {
        *requirements[i] = false;
        test(!accepts(&plan, observed, count), "other required result");
        *requirements[i] = true;
    }
    for (unsigned i = 0; i < count; i += 1)
    {
        observed[i].run.attempt = 1;
    }
    test(!accepts(&plan, observed, count), "internally consistent but stale set");
    printf("%s\tincomplete pages, existing check, either context, whole prior attempt\treject\n", scope);
}

int main(void)
{
    check_contract(false);
    check_contract(true);
    puts("attempt controls PASS");
    return 0;
}
