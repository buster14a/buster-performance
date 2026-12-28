// Private include path of the experiment only. Keep the pinned implementation callable by the A/B harness.
#pragma once
#include_next <buster/compiler/opt/b2_soa.c>
#include <joint.h>
#ifdef BUSTER_JOINT_AUDIT
#include <audit.h>
#define wf_b2_soa_run_func joint_audit
#else
#define wf_b2_soa_run_func joint_run
#endif
