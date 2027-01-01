#define main wf_count_driver_v1_main
#include "wf_count_driver_v1_prefix.c"
#undef main

static void check_case(const char* name, const char* grp, const char* json_txt)
{
    const WfCntGroupDef* const g = wf_cnt_find_group(grp);
    const WfCntPerfResult r = wf_cnt_parse_and_validate_perf_json(json_txt, g, 99.5);
    printf("[PRE-FIX v1] %-34s ok=%d err='%s' ev0=%.0f l2_diff=%.0f%s\n",
           name, r.ok ? 1 : 0, r.err, r.ev[0].value, r.l2_diff,
           r.ok ? "  [PRE-FIX ESCAPE CONFIRMED]" : "");
}

int main(void)
{
    // Fault 1a: Duplicate valid cycles:u with second conflicting value (last value silently wins!)
    const char* f1a =
        "{\"counter-value\" : \"46700000.000000\", \"event\" : \"cycles:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"99999999.000000\", \"event\" : \"cycles:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"3500000.000000\", \"event\" : \"cycles:k\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"104107000.000000\", \"event\" : \"instructions:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"14000000.000000\", \"event\" : \"ex_ret_brn:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"120000.000000\", \"event\" : \"ex_ret_brn_misp:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"250.000000\", \"event\" : \"page-faults\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"250.000000\", \"event\" : \"minor-faults\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";
    check_case("F1a_dup_cycles_u_conflict", "G1", f1a);

    // Fault 1b: Duplicate cycles:u via alias cpu/cycles/u
    const char* f1b =
        "{\"counter-value\" : \"46700000.000000\", \"event\" : \"cycles:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"88888888.000000\", \"event\" : \"cpu/cycles/u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"3500000.000000\", \"event\" : \"cycles:k\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"104107000.000000\", \"event\" : \"instructions:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"14000000.000000\", \"event\" : \"ex_ret_brn:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"120000.000000\", \"event\" : \"ex_ret_brn_misp:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"250.000000\", \"event\" : \"page-faults\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"250.000000\", \"event\" : \"minor-faults\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";
    check_case("F1b_dup_cycles_u_alias", "G1", f1b);

    // Fault 1c: Extra unexpected event row in JSON
    const char* f1c =
        "{\"counter-value\" : \"110000000.000000\", \"event\" : \"ex_ret_ops:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"104107000.000000\", \"event\" : \"instructions:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"46700000.000000\", \"event\" : \"cycles:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"12345.000000\", \"event\" : \"unexpected_extra:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";
    check_case("F1c_extra_event_row", "G4", f1c);

    // Fault 1d: Invalid trailing garbage on unquoted numeric field ("pcnt-running" : 100oops)
    const char* f1d =
        "{\"counter-value\" : \"110000000.000000\", \"event\" : \"ex_ret_ops:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100oops}\n"
        "{\"counter-value\" : \"104107000.000000\", \"event\" : \"instructions:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"46700000.000000\", \"event\" : \"cycles:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";
    check_case("F1d_trailing_garbage_100oops", "G4", f1d);

    // Fault 1e: Quietly wrong G3 count (1-event mismatch at synchronized equal runtime & 100.00% running)
    const char* f1e =
        "{\"counter-value\" : \"15000.000000\", \"event\" : \"l2_cache_req_stat.ic_access_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"14000.000000\", \"event\" : \"l2_cache_req_stat.ic_hit_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"80000.000000\", \"event\" : \"l2_cache_req_stat.dc_access_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"60000.000000\", \"event\" : \"l2_cache_req_stat.dc_hit_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n"
        "{\"counter-value\" : \"21001.000000\", \"event\" : \"l2_cache_req_stat.ic_dc_miss_in_l2:u\", \"event-runtime\" : 9100000, \"pcnt-running\" : 100.00}\n";
    check_case("F1e_g3_one_event_off", "G3", f1e);
    return 0;
}
