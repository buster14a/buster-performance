#!/usr/bin/env python3
"""
Trial D (#7195) functional & diagnostic comparator (v4, hardened).
One-off external-record analysis script; not committed to buster.

Compares two compiler drivers (e.g. buster-cc vs buster-opt at -O0, or D0 vs D1v2
at -O0 / -O2 via --opt-flag) across all 424 units of c-testsuite, SQLite (including
shell), Lua, zlib, libpng, and PCRE2, with equal paths and clean new-output state.

Rules enforced:
- No -w suppression in the primary sweep; also runs with -w where normal commands
  use -w, preserving both full tables.
- No prefix stripping or diagnostic normalization; raw stdout, stderr, exit codes,
  object existence, sizes, SHA-256, and exact byte-level cmp results are preserved.
- Fail-closed harness checks: signal termination (rc < 0), shell/exec/signal-encoded
  exit (rc >= 126), abnormal non-compiler exit (rc not in {0, 1}), silent non-zero
  exit (empty stdout & stderr), pre-existing output file, exit 0 without regular
  non-empty object, or non-zero exit leaving output file behind are ALL classified
  as harness errors (never passing even if both arms fail identically).
- Distinct overall exit codes:
    0 (EXIT_OK):            all units exact_match, 0 harness errors, controls PASS
    1 (EXIT_MISMATCH):      >=1 unit mismatch, 0 harness errors, controls PASS
    2 (EXIT_HARNESS_FAULT): >=1 harness error OR any control FAIL
"""
import argparse
import concurrent.futures
import csv
import difflib
import hashlib
import json
import os
import shutil
import stat
import subprocess
import sys
import tempfile

EXIT_OK = 0
EXIT_MISMATCH = 1
EXIT_HARNESS_FAULT = 2


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_file(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            chunk = f.read(1 << 20)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest()


def first_diff_byte(path_a: str, path_b: str):
    """Exact byte-by-byte comparison (equivalent to cmp -l first mismatch)."""
    with open(path_a, "rb") as fa, open(path_b, "rb") as fb:
        offset = 0
        while True:
            ba = fa.read(1 << 20)
            bb = fb.read(1 << 20)
            if ba == bb:
                if not ba:
                    return None
                offset += len(ba)
                continue
            n = min(len(ba), len(bb))
            for i in range(n):
                if ba[i] != bb[i]:
                    return f"byte {offset + i + 1}: 0x{ba[i]:02x} vs 0x{bb[i]:02x}"
            if len(ba) != len(bb):
                shorter = "arm_a" if len(ba) < len(bb) else "arm_b"
                return f"EOF on {shorter} after byte {offset + n}"


def abnormal_rc_error(rc: int, stdout_len: int, stderr_len: int) -> str:
    """Classify signal termination and abnormal non-compiler exits as harness errors."""
    if rc < 0:
        return f"killed by signal {-rc}"
    if rc >= 126:
        detail = f"signal {rc - 128}" if rc >= 128 else "exec failure"
        return f"abnormal/shell exit code {rc} ({detail})"
    if rc not in (0, 1):
        return f"abnormal non-compiler exit code {rc}"
    if rc != 0 and stdout_len == 0 and stderr_len == 0:
        return f"abnormal silent non-zero exit {rc} with empty stdout and stderr"
    return ""


def run_one_arm(binary: str, args: list, cwd: str, out_rel: str, save_obj_path: str, timeout: int = 120):
    """
    Runs one compiler invocation in `cwd` expecting output at `os.path.join(cwd, out_rel)`.
    Refuses if `out_path` already exists before invocation (guards against stale files).
    """
    out_path = os.path.join(cwd, out_rel)
    if os.path.lexists(out_path):
        return {
            "harness_error": f"pre-existing stale output before spawn: {out_path}",
            "rc": -999,
            "stdout": b"",
            "stderr": b"",
            "obj_exists": True,
            "obj_regular": False,
            "obj_size": -1,
            "obj_sha256": "",
        }
    cmd = [binary] + args
    proc = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=timeout)
    obj_exists = os.path.lexists(out_path)
    obj_regular = False
    obj_size = 0
    obj_sha = ""
    errs = []

    rc_err = abnormal_rc_error(proc.returncode, len(proc.stdout), len(proc.stderr))
    if rc_err:
        errs.append(rc_err)

    if obj_exists:
        st = os.lstat(out_path)
        obj_regular = stat.S_ISREG(st.st_mode)
        if obj_regular:
            obj_size = st.st_size
            obj_sha = sha256_file(out_path)
            if save_obj_path:
                shutil.copy2(out_path, save_obj_path)
            os.unlink(out_path)
        else:
            errs.append(f"output is not a regular file (mode={oct(st.st_mode)})")
            if stat.S_ISLNK(st.st_mode):
                os.unlink(out_path)
    if proc.returncode == 0 and (not obj_exists or not obj_regular or obj_size == 0):
        errs.append(
            f"exit 0 without regular non-empty object (exists={obj_exists}, regular={obj_regular}, size={obj_size})"
        )
    if proc.returncode != 0 and obj_exists:
        errs.append(f"non-zero exit {proc.returncode} left output file behind (size={obj_size})")
    return {
        "harness_error": "; ".join(errs),
        "rc": proc.returncode,
        "stdout": proc.stdout,
        "stderr": proc.stderr,
        "obj_exists": obj_exists,
        "obj_regular": obj_regular,
        "obj_size": obj_size,
        "obj_sha256": obj_sha,
    }


def classify_stderr_diff(err_a: bytes, err_b: bytes) -> str:
    """
    Distinguishes driver-name / fatal-prefix-only differences from substantive differences,
    WITHOUT discarding either (both remain mismatches).
    """
    if err_a == err_b:
        return "equal"
    norm_a = err_a.replace(b"buster-cc:", b"<TOOL>:").replace(b"buster-opt:", b"<TOOL>:").replace(
        b"fatal error: wavefront compile failed", b"fatal error: <WF> compile failed"
    ).replace(
        b"fatal error: wavefront opt compile failed", b"fatal error: <WF> compile failed"
    )
    norm_b = err_b.replace(b"buster-cc:", b"<TOOL>:").replace(b"buster-opt:", b"<TOOL>:").replace(
        b"fatal error: wavefront compile failed", b"fatal error: <WF> compile failed"
    ).replace(
        b"fatal error: wavefront opt compile failed", b"fatal error: <WF> compile failed"
    )
    if norm_a == norm_b:
        return "driver_or_fatal_prefix_only"
    return "substantive"


OPT_FLAG = "-O0"


def compare_unit(unit: dict, bin_a: str, bin_b: str, out_root: str, with_w: bool, work_base: str, corpus_mode: bool = True):
    uid = unit["id"]
    mode_tag = "with_w" if with_w else "no_w"
    raw_dir = os.path.join(out_root, "raw", mode_tag, uid)
    os.makedirs(raw_dir, exist_ok=True)
    run_dir = os.path.join(work_base, f"{mode_tag}_{uid}")
    os.makedirs(run_dir, exist_ok=True)

    args = [OPT_FLAG]
    if with_w:
        args.append("-w")
    args.extend(["-c"])
    args.extend(unit["flags"])
    args.extend([unit["src"], "-o", "out.o"])

    obj_a_saved = os.path.join(run_dir, "arm_a.o")
    obj_b_saved = os.path.join(run_dir, "arm_b.o")

    res_a = run_one_arm(bin_a, args, run_dir, "out.o", obj_a_saved)
    res_b = run_one_arm(bin_b, args, run_dir, "out.o", obj_b_saved)

    cmp_result = "n/a"
    if res_a["obj_exists"] and res_b["obj_exists"] and res_a["obj_regular"] and res_b["obj_regular"]:
        diff = first_diff_byte(obj_a_saved, obj_b_saved)
        cmp_result = "equal" if diff is None else f"DIFF: {diff}"
    elif res_a["obj_exists"] != res_b["obj_exists"]:
        cmp_result = f"PRESENCE_DIFF: a={res_a['obj_exists']} b={res_b['obj_exists']}"

    keep_objs = cmp_result.startswith("DIFF") or cmp_result.startswith("PRESENCE_DIFF")
    if keep_objs:
        if os.path.exists(obj_a_saved):
            shutil.copy2(obj_a_saved, os.path.join(raw_dir, "cc.o"))
        if os.path.exists(obj_b_saved):
            shutil.copy2(obj_b_saved, os.path.join(raw_dir, "opt.o"))
    shutil.rmtree(run_dir, ignore_errors=True)

    stdout_eq = res_a["stdout"] == res_b["stdout"]
    stderr_eq = res_a["stderr"] == res_b["stderr"]
    rc_eq = res_a["rc"] == res_b["rc"]
    obj_eq = (
        (res_a["rc"] == 0 and res_b["rc"] == 0 and cmp_result == "equal")
        or (res_a["rc"] == 1 and res_b["rc"] == 1 and not res_a["obj_exists"] and not res_b["obj_exists"])
    )
    if corpus_mode:
        if not os.path.isabs(unit["src"]) or not os.path.isfile(unit["src"]):
            res_a["harness_error"] = (res_a["harness_error"] + "; " if res_a["harness_error"] else "") + f"missing_or_relative_corpus_source:{unit['src']}"
        if b"cannot open source file" in res_a["stderr"]:
            res_a["harness_error"] = (res_a["harness_error"] + "; " if res_a["harness_error"] else "") + "cannot_open_corpus_source"
        if b"cannot open source file" in res_b["stderr"]:
            res_b["harness_error"] = (res_b["harness_error"] + "; " if res_b["harness_error"] else "") + "cannot_open_corpus_source"
    harness_ok = (res_a["harness_error"] == "") and (res_b["harness_error"] == "")
    exact_match = harness_ok and rc_eq and stdout_eq and stderr_eq and obj_eq
    stderr_class = classify_stderr_diff(res_a["stderr"], res_b["stderr"])

    if not exact_match or res_a["stdout"] or res_b["stdout"] or res_a["stderr"] or res_b["stderr"]:
        with open(os.path.join(raw_dir, "cc.stdout"), "wb") as f:
            f.write(res_a["stdout"])
        with open(os.path.join(raw_dir, "opt.stdout"), "wb") as f:
            f.write(res_b["stdout"])
        with open(os.path.join(raw_dir, "cc.stderr"), "wb") as f:
            f.write(res_a["stderr"])
        with open(os.path.join(raw_dir, "opt.stderr"), "wb") as f:
            f.write(res_b["stderr"])
        if not stderr_eq:
            diff_txt = "".join(
                difflib.unified_diff(
                    res_a["stderr"].decode("utf-8", errors="replace").splitlines(keepends=True),
                    res_b["stderr"].decode("utf-8", errors="replace").splitlines(keepends=True),
                    fromfile="buster-cc.stderr",
                    tofile="buster-opt.stderr",
                )
            )
            with open(os.path.join(raw_dir, "stderr.diff"), "w", encoding="utf-8") as f:
                f.write(diff_txt)
        if not stdout_eq:
            diff_txt = "".join(
                difflib.unified_diff(
                    res_a["stdout"].decode("utf-8", errors="replace").splitlines(keepends=True),
                    res_b["stdout"].decode("utf-8", errors="replace").splitlines(keepends=True),
                    fromfile="buster-cc.stdout",
                    tofile="buster-opt.stdout",
                )
            )
            with open(os.path.join(raw_dir, "stdout.diff"), "w", encoding="utf-8") as f:
                f.write(diff_txt)
    else:
        os.rmdir(raw_dir)

    reasons = []
    if res_a["harness_error"]:
        reasons.append(f"cc_harness:{res_a['harness_error']}")
    if res_b["harness_error"]:
        reasons.append(f"opt_harness:{res_b['harness_error']}")
    if not rc_eq:
        reasons.append(f"rc:{res_a['rc']}!={res_b['rc']}")
    if not obj_eq:
        reasons.append(f"obj:{cmp_result}")
    if not stdout_eq:
        reasons.append("stdout_diff")
    if not stderr_eq:
        reasons.append(f"stderr_diff({stderr_class})")

    return {
        "id": uid,
        "corpus": unit["corpus"],
        "tier": unit["tier"],
        "rel_src": unit["rel_src"],
        "src": unit["src"],
        "src_sha256": unit["src_sha256"],
        "flags": " ".join(args),
        "mode": mode_tag,
        "exact_match": exact_match,
        "harness_error": not harness_ok,
        "reasons": ";".join(reasons) if reasons else "OK",
        "cc_rc": res_a["rc"],
        "opt_rc": res_b["rc"],
        "cc_obj_exists": int(res_a["obj_exists"]),
        "opt_obj_exists": int(res_b["obj_exists"]),
        "cc_obj_size": res_a["obj_size"],
        "opt_obj_size": res_b["obj_size"],
        "cc_obj_sha256": res_a["obj_sha256"],
        "opt_obj_sha256": res_b["obj_sha256"],
        "cmp": cmp_result,
        "cc_stdout_len": len(res_a["stdout"]),
        "opt_stdout_len": len(res_b["stdout"]),
        "cc_stdout_sha256": sha256_bytes(res_a["stdout"]),
        "opt_stdout_sha256": sha256_bytes(res_b["stdout"]),
        "cc_stderr_len": len(res_a["stderr"]),
        "opt_stderr_len": len(res_b["stderr"]),
        "cc_stderr_sha256": sha256_bytes(res_a["stderr"]),
        "opt_stderr_sha256": sha256_bytes(res_b["stderr"]),
        "stderr_class": stderr_class,
        "cc_stderr_sample": res_a["stderr"].decode("utf-8", errors="replace")[:300],
        "opt_stderr_sample": res_b["stderr"].decode("utf-8", errors="replace")[:300],
    }


def evaluate_row_from_tsv(r: dict) -> dict:
    """Re-evaluate a saved TSV row fail-closed (handles both pre-hardening and hardened TSVs)."""
    cc_rc = int(r["cc_rc"])
    opt_rc = int(r["opt_rc"])
    cc_out = int(r["cc_stdout_len"])
    opt_out = int(r["opt_stdout_len"])
    cc_err = int(r["cc_stderr_len"])
    opt_err = int(r["opt_stderr_len"])
    cc_obj = int(r["cc_obj_exists"])
    opt_obj = int(r["opt_obj_exists"])
    cc_sz = int(r["cc_obj_size"])
    opt_sz = int(r["opt_obj_size"])
    reasons = r.get("reasons", "")

    h_errs = []
    if "cc_harness:" in reasons or "opt_harness:" in reasons:
        h_errs.append("recorded_harness_error")
    if "cannot open source file" in r.get("cc_stderr_sample", "") or "cannot open source file" in r.get("opt_stderr_sample", ""):
        h_errs.append("cannot_open_corpus_source")
    if " ./" in r.get("flags", "") or r.get("flags", "").startswith("./"):
        h_errs.append("relative_corpus_source_in_flags")
    for side, rc, ol, el, ox, sz in (
        ("cc", cc_rc, cc_out, cc_err, cc_obj, cc_sz),
        ("opt", opt_rc, opt_out, opt_err, opt_obj, opt_sz),
    ):
        ae = abnormal_rc_error(rc, ol, el)
        if ae:
            h_errs.append(f"{side}:{ae}")
        if rc == 0 and (ox == 0 or sz <= 0):
            h_errs.append(f"{side}:exit0_no_object")
        if rc != 0 and ox != 0:
            h_errs.append(f"{side}:nonzero_left_object")

    harness_error = bool(h_errs)
    exact_match = (
        not harness_error
        and r["exact_match"].lower() == "true"
        and cc_rc == opt_rc
        and r["cc_stdout_sha256"] == r["opt_stdout_sha256"]
        and r["cc_stderr_sha256"] == r["opt_stderr_sha256"]
        and ((cc_rc == 0 and r["cmp"] == "equal") or (cc_rc == 1 and cc_obj == 0 and opt_obj == 0))
    )
    out = dict(r)
    out["cc_rc"] = cc_rc
    out["opt_rc"] = opt_rc
    out["exact_match"] = exact_match
    out["harness_error"] = harness_error
    if h_errs and "recorded_harness_error" not in h_errs:
        out["reasons"] = (reasons + ";" if reasons and reasons != "OK" else "") + ";".join(h_errs)
    return out


def decide_overall_exit(all_rows: list, ctrl_ok: bool, controls_skipped: bool = False, ext_ctrl_ref: str = "") -> tuple:
    """
    Distinct exit code policy:
      EXIT_HARNESS_FAULT (2): any control FAIL or any unit harness_error or empty unit set
      EXIT_MISMATCH (1):      controls PASS (or explicitly skipped), 0 harness_errors, >=1 unit exact_match==False
      EXIT_OK (0):            controls PASS (or explicitly skipped), 0 harness_errors, all units exact_match==True
    Never reports controls_ok=True when --skip-controls was passed.
    """
    if not all_rows:
        return EXIT_HARNESS_FAULT, "HARNESS_FAULT(no_units_evaluated)"
    harness_faults = sum(1 for r in all_rows if r.get("harness_error"))
    mismatches = sum(1 for r in all_rows if not r.get("exact_match") and not r.get("harness_error"))
    if controls_skipped:
        ref_note = ext_ctrl_ref if ext_ctrl_ref else "unverified_in_this_run"
        ctrl_tag = f"controls=SKIPPED(external={ref_note})"
    else:
        ctrl_tag = f"controls_ok={ctrl_ok}"
    if (not controls_skipped and not ctrl_ok) or harness_faults > 0:
        return (
            EXIT_HARNESS_FAULT,
            f"HARNESS_FAULT({ctrl_tag}, harness_errors={harness_faults}, unit_mismatches={mismatches})",
        )
    if mismatches > 0:
        return (
            EXIT_MISMATCH,
            f"UNIT_MISMATCH({ctrl_tag}, harness_errors=0, unit_mismatches={mismatches})",
        )
    return EXIT_OK, f"EXACT_MATCH({ctrl_tag}, harness_errors=0, units={len(all_rows)})"


def cross_check_stage0(all_rows: list, stage0_dir: str, require_full_424: bool = True) -> tuple:
    """
    Independent cross-check against Stage 0 frozen reference tables (results_no_w.tsv, results_with_w.tsv):
    verifies exact 424 ID population (401 acc / 23 rej per mode), exact src_sha256, and exact reference
    buster-cc rc, obj_sha256, stdout_sha256, and stderr_sha256 for every unit (zero silent drops).
    """
    errs = []
    checked = 0
    for mode_tag in ("no_w", "with_w"):
        ref_path = os.path.join(stage0_dir, f"results_{mode_tag}.tsv")
        if not os.path.isfile(ref_path):
            return False, f"missing Stage 0 reference {ref_path}"
        with open(ref_path, encoding="utf-8") as f:
            ref_by_id = {r["id"]: r for r in csv.DictReader(f, delimiter="\t")}
        cur_rows = [r for r in all_rows if r["mode"] == mode_tag]
        cur_by_id = {r["id"]: r for r in cur_rows}
        if len(cur_by_id) != len(cur_rows):
            errs.append(f"{mode_tag}: duplicate IDs in table ({len(cur_rows)} rows, {len(cur_by_id)} unique)")
        if require_full_424:
            if set(cur_by_id.keys()) != set(ref_by_id.keys()):
                miss = sorted(set(ref_by_id) - set(cur_by_id))
                extra = sorted(set(cur_by_id) - set(ref_by_id))
                errs.append(f"{mode_tag}: ID set mismatch missing={miss[:5]} extra={extra[:5]}")
            acc = sum(1 for r in cur_rows if int(r["cc_rc"]) == 0)
            rej = sum(1 for r in cur_rows if int(r["cc_rc"]) != 0)
            if acc != 401 or rej != 23:
                errs.append(f"{mode_tag}: population {acc}/{rej} != required 401/23")
        for uid, cur in sorted(cur_by_id.items()):
            ref = ref_by_id.get(uid)
            if ref is None:
                errs.append(f"{mode_tag}/{uid}: unknown ID not in Stage 0")
                continue
            checked += 1
            if cur["src_sha256"] != ref["src_sha256"]:
                errs.append(f"{mode_tag}/{uid}: src_sha256 mismatch")
            if int(cur["cc_rc"]) != int(ref["cc_rc"]):
                errs.append(f"{mode_tag}/{uid}: cc_rc {cur['cc_rc']} != stage0 {ref['cc_rc']}")
            if cur["cc_obj_sha256"] != ref["cc_obj_sha256"]:
                errs.append(f"{mode_tag}/{uid}: cc_obj_sha256 mismatch")
            if cur["cc_stdout_sha256"] != ref["cc_stdout_sha256"]:
                errs.append(f"{mode_tag}/{uid}: cc_stdout_sha256 mismatch")
            if cur["cc_stderr_sha256"] != ref["cc_stderr_sha256"]:
                errs.append(f"{mode_tag}/{uid}: cc_stderr_sha256 mismatch")
    if errs:
        return False, f"FAIL({len(errs)} diffs across {checked} checked: {errs[:5]})"
    return True, f"PASS(checked={checked}, exact_401_acc_23_rej_and_ref_hashes)"


def prepare_library_headers(inputs_root: str, prep_root: str):
    png_prep = os.path.join(prep_root, "libpng")
    pcre2_prep = os.path.join(prep_root, "pcre2")
    os.makedirs(png_prep, exist_ok=True)
    os.makedirs(pcre2_prep, exist_ok=True)
    copies = [
        (os.path.join(inputs_root, "libpng/scripts/pnglibconf.h.prebuilt"), os.path.join(png_prep, "pnglibconf.h")),
        (os.path.join(inputs_root, "pcre2/src/config.h.generic"), os.path.join(pcre2_prep, "config.h")),
        (os.path.join(inputs_root, "pcre2/src/pcre2.h.generic"), os.path.join(pcre2_prep, "pcre2.h")),
        (os.path.join(inputs_root, "pcre2/src/pcre2_chartables.c.dist"), os.path.join(pcre2_prep, "pcre2_chartables.c")),
    ]
    hashes = {}
    for src, dst in copies:
        shutil.copy2(src, dst)
        hashes[dst] = sha256_file(dst)
    return png_prep, pcre2_prep, hashes


def discover_units(repo_root: str, inputs_root: str, prep_root: str):
    png_prep, pcre2_prep, prep_hashes = prepare_library_headers(inputs_root, prep_root)
    units = []
    seen_ids = set()

    def add_unit(corpus: str, tier: str, rel_src: str, src_path: str, flags: list, tag: str = ""):
        base_id = f"{corpus}__{rel_src.replace('/', '_').replace('.', '_')}"
        if tag:
            base_id = f"{base_id}__{tag}"
        assert base_id not in seen_ids, f"duplicate id {base_id}"
        seen_ids.add(base_id)
        units.append({
            "id": base_id,
            "corpus": corpus,
            "tier": tier,
            "rel_src": rel_src if not tag else f"{rel_src} [{tag}]",
            "src": src_path,
            "src_sha256": sha256_file(src_path),
            "flags": list(flags),
        })

    # 1. c-testsuite (220 single-exec units)
    ct_dir = os.path.join(inputs_root, "c-testsuite/tests/single-exec")
    for fn in sorted(os.listdir(ct_dir)):
        if fn.endswith(".c"):
            add_unit("c-testsuite", "gate", fn, os.path.join(ct_dir, fn), [])

    # 2. SQLite (sqlite3.c and shell.c in sys0 and cli14 configurations)
    sq_dir = os.path.join(inputs_root, "corpus/sqlite")
    add_unit("sqlite", "gate", "sqlite3.c", os.path.join(sq_dir, "sqlite3.c"),
             ["-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{sq_dir}"], tag="sys0")
    add_unit("sqlite", "gate", "shell.c", os.path.join(sq_dir, "shell.c"),
             [f"-I{sq_dir}"], tag="sys0")
    cli14_flags = [
        f"-I{sq_dir}",
        "-DSQLITE_THREADSAFE=0",
        "-DSQLITE_ENABLE_FTS4",
        "-DSQLITE_ENABLE_FTS5",
        "-DSQLITE_ENABLE_GEOPOLY",
        "-DSQLITE_ENABLE_MATH_FUNCTIONS",
        "-DSQLITE_ENABLE_DBPAGE_VTAB",
        "-DSQLITE_ENABLE_DBSTAT_VTAB",
        "-DSQLITE_ENABLE_BYTECODE_VTAB",
        "-DSQLITE_ENABLE_OFFSET_SQL_FUNC",
        "-DSQLITE_ENABLE_STMTVTAB",
        "-DSQLITE_ENABLE_EXPLAIN_COMMENTS",
        "-DSQLITE_ENABLE_UNKNOWN_SQL_FUNCTION",
        "-DSQLITE_ENABLE_RTREE",
    ]
    add_unit("sqlite", "gate", "sqlite3.c", os.path.join(sq_dir, "sqlite3.c"), cli14_flags, tag="cli14")
    add_unit("sqlite", "gate", "shell.c", os.path.join(sq_dir, "shell.c"), cli14_flags, tag="cli14")

    # 3. Lua 5.4.8 (33 gate units + luac.c)
    lua_dir = os.path.join(inputs_root, "lua/src")
    lua_flags = ["-std=gnu99", "-DLUA_COMPAT_5_3", "-DLUA_USE_LINUX"]
    for fn in sorted(os.listdir(lua_dir)):
        if fn.endswith(".c"):
            tier = "gate" if fn != "luac.c" else "repo-extra"
            add_unit("lua", tier, f"src/{fn}", os.path.join(lua_dir, fn), lua_flags)

    # 4. zlib (15 lib + test/example.c + @zlib_round_trip.c gate units, plus all other repo .c files)
    zlib_dir = os.path.join(inputs_root, "zlib")
    zlib_flags = [f"-I{zlib_dir}", "-DHAVE_UNISTD_H", "-DHAVE_STDARG_H"]
    zlib_gate = {
        "adler32.c", "compress.c", "crc32.c", "deflate.c", "gzclose.c", "gzlib.c",
        "gzread.c", "gzwrite.c", "infback.c", "inffast.c", "inflate.c", "inftrees.c",
        "trees.c", "uncompr.c", "zutil.c", "test/example.c",
    }
    zlib_all = []
    for root, _, files in os.walk(zlib_dir):
        if "/.git" in root or root.endswith("/.git"):
            continue
        for fn in files:
            if fn.endswith(".c"):
                rel = os.path.relpath(os.path.join(root, fn), zlib_dir)
                zlib_all.append(rel)
    for rel in sorted(zlib_all):
        tier = "gate" if rel in zlib_gate else "repo-extra"
        add_unit("zlib", tier, rel, os.path.join(zlib_dir, rel), zlib_flags)
    add_unit("zlib", "gate", "@zlib_round_trip.c",
             os.path.join(repo_root, "src/samples/compiler/libraries/zlib_round_trip.c"), zlib_flags)

    # 5. libpng (15 lib + pngtest.c + @png_pixels.c gate units, plus all other repo .c files)
    png_dir = os.path.join(inputs_root, "libpng")
    png_flags = [f"-I{png_prep}", f"-I{png_dir}", f"-I{zlib_dir}", "-DPNG_INTEL_SSE_OPT=0"]
    png_gate = {
        "png.c", "pngerror.c", "pngget.c", "pngmem.c", "pngpread.c", "pngread.c",
        "pngrio.c", "pngrtran.c", "pngrutil.c", "pngset.c", "pngtrans.c", "pngwio.c",
        "pngwrite.c", "pngwtran.c", "pngwutil.c", "pngtest.c",
    }
    png_all = []
    for root, _, files in os.walk(png_dir):
        if "/.git" in root or root.endswith("/.git"):
            continue
        for fn in files:
            if fn.endswith(".c"):
                rel = os.path.relpath(os.path.join(root, fn), png_dir)
                png_all.append(rel)
    for rel in sorted(png_all):
        tier = "gate" if rel in png_gate else "repo-extra"
        add_unit("libpng", tier, rel, os.path.join(png_dir, rel), png_flags)
    add_unit("libpng", "gate", "@png_pixels.c",
             os.path.join(repo_root, "src/samples/compiler/libraries/png_pixels.c"), png_flags)

    # 6. PCRE2 (32 lib + src/pcre2test.c gate units, plus all other repo .c files)
    pcre2_dir = os.path.join(inputs_root, "pcre2")
    pcre2_lib_flags = [
        f"-I{pcre2_prep}", f"-I{pcre2_dir}", f"-I{pcre2_dir}/src",
        "-DHAVE_CONFIG_H", "-DHAVE_UNISTD_H", "-DSUPPORT_PCRE2_8",
        "-DSUPPORT_UNICODE", "-DPCRE2_CODE_UNIT_WIDTH=8",
    ]
    pcre2_prog_flags = [
        f"-I{pcre2_prep}", f"-I{pcre2_dir}", f"-I{pcre2_dir}/src",
        "-DHAVE_CONFIG_H", "-DHAVE_UNISTD_H", "-DSUPPORT_PCRE2_8",
        "-DSUPPORT_UNICODE",
    ]
    pcre2_gate_lib = {
        "src/pcre2_auto_possess.c", "src/pcre2_chkdint.c", "src/pcre2_compile.c",
        "src/pcre2_compile_cgroup.c", "src/pcre2_compile_class.c", "src/pcre2_config.c",
        "src/pcre2_context.c", "src/pcre2_convert.c", "src/pcre2_dfa_match.c",
        "src/pcre2_error.c", "src/pcre2_extuni.c", "src/pcre2_find_bracket.c",
        "src/pcre2_jit_compile.c", "src/pcre2_maketables.c", "src/pcre2_match.c",
        "src/pcre2_match_data.c", "src/pcre2_match_next.c", "src/pcre2_newline.c",
        "src/pcre2_ord2utf.c", "src/pcre2_pattern_info.c", "src/pcre2_script_run.c",
        "src/pcre2_serialize.c", "src/pcre2_string_utils.c", "src/pcre2_study.c",
        "src/pcre2_substitute.c", "src/pcre2_substring.c", "src/pcre2_tables.c",
        "src/pcre2_ucd.c", "src/pcre2_valid_utf.c", "src/pcre2_xclass.c",
        "src/pcre2posix.c",
    }
    add_unit("pcre2", "gate", "+pcre2_chartables.c",
             os.path.join(pcre2_prep, "pcre2_chartables.c"), pcre2_lib_flags)
    pcre2_all = []
    for root, _, files in os.walk(pcre2_dir):
        if "/.git" in root or root.endswith("/.git"):
            continue
        for fn in files:
            if fn.endswith(".c"):
                rel = os.path.relpath(os.path.join(root, fn), pcre2_dir)
                pcre2_all.append(rel)
    for rel in sorted(pcre2_all):
        if rel == "src/pcre2test.c":
            add_unit("pcre2", "gate", rel, os.path.join(pcre2_dir, rel), pcre2_prog_flags)
        elif rel in pcre2_gate_lib:
            add_unit("pcre2", "gate", rel, os.path.join(pcre2_dir, rel), pcre2_lib_flags)
        else:
            add_unit("pcre2", "repo-extra", rel, os.path.join(pcre2_dir, rel), pcre2_lib_flags)

    for u in units:
        assert os.path.isabs(u["src"]) and os.path.isfile(u["src"]), f"Invalid corpus source path: {u['id']} -> {u['src']}"
    return units, prep_hashes


def write_tsv(path: str, rows: list):
    cols = [
        "id", "corpus", "tier", "rel_src", "mode", "exact_match", "harness_error", "reasons",
        "cc_rc", "opt_rc", "cc_obj_exists", "opt_obj_exists",
        "cc_obj_size", "opt_obj_size", "cc_obj_sha256", "opt_obj_sha256", "cmp",
        "cc_stdout_len", "opt_stdout_len", "cc_stdout_sha256", "opt_stdout_sha256",
        "cc_stderr_len", "opt_stderr_len", "cc_stderr_sha256", "opt_stderr_sha256",
        "stderr_class", "src_sha256", "flags",
    ]
    with open(path, "w", encoding="utf-8") as f:
        f.write("\t".join(cols) + "\n")
        for r in rows:
            f.write("\t".join(str(r[c]).replace("\t", " ").replace("\n", " ") for c in cols) + "\n")


def summarize(rows: list, label: str):
    total = len(rows)
    exact = sum(1 for r in rows if r["exact_match"])
    herr = sum(1 for r in rows if r.get("harness_error"))
    both_acc = sum(1 for r in rows if r["cc_rc"] == 0 and r["opt_rc"] == 0 and not r.get("harness_error"))
    both_rej = sum(1 for r in rows if r["cc_rc"] == 1 and r["opt_rc"] == 1 and not r.get("harness_error"))
    rc_diff = sum(1 for r in rows if r["cc_rc"] != r["opt_rc"])
    obj_eq_acc = sum(1 for r in rows if r["cc_rc"] == 0 and r["opt_rc"] == 0 and r["cmp"] == "equal" and not r.get("harness_error"))
    obj_diff_acc = sum(1 for r in rows if r["cc_rc"] == 0 and r["opt_rc"] == 0 and r["cmp"] != "equal" and not r.get("harness_error"))
    stderr_prefix_only = sum(1 for r in rows if r["stderr_class"] == "driver_or_fatal_prefix_only")
    stderr_substantive = sum(1 for r in rows if r["stderr_class"] == "substantive")
    stdout_diff = sum(1 for r in rows if r["cc_stdout_sha256"] != r["opt_stdout_sha256"])

    print(f"=== SUMMARY ({label}) ===")
    print(f"  total={total} exact_match={exact} mismatch={total - exact - herr} harness_errors={herr}")
    print(f"  both_accepted={both_acc} (obj_byte_equal={obj_eq_acc}, obj_diff={obj_diff_acc})")
    print(f"  both_rejected={both_rej} rc_mismatch={rc_diff}")
    print(f"  stdout_diff={stdout_diff} stderr_prefix_only={stderr_prefix_only} stderr_substantive={stderr_substantive}")

    by_corpus = {}
    for r in rows:
        key = (r["corpus"], r["tier"])
        by_corpus.setdefault(key, []).append(r)
    print("  Per (corpus, tier):")
    for (c, t), grp in sorted(by_corpus.items()):
        acc = sum(1 for r in grp if r["cc_rc"] == 0 and r["opt_rc"] == 0 and not r.get("harness_error"))
        rej = sum(1 for r in grp if r["cc_rc"] == 1 and r["opt_rc"] == 1 and not r.get("harness_error"))
        rcd = sum(1 for r in grp if r["cc_rc"] != r["opt_rc"])
        eq = sum(1 for r in grp if r["exact_match"])
        he = sum(1 for r in grp if r.get("harness_error"))
        od = sum(1 for r in grp if r["cc_rc"] == 0 and r["opt_rc"] == 0 and r["cmp"] != "equal" and not r.get("harness_error"))
        ep = sum(1 for r in grp if r["stderr_class"] == "driver_or_fatal_prefix_only")
        es = sum(1 for r in grp if r["stderr_class"] == "substantive")
        print(f"    {c:12s} {t:10s}: n={len(grp):3d} acc={acc:3d} rej={rej:3d} rc_diff={rcd:2d} exact={eq:3d} obj_diff={od:2d} harness_err={he:2d} err_prefix={ep:2d} err_subst={es:2d}")


def run_controls(bin_a: str, bin_b: str, inputs_root: str, ctrl_root: str):
    """
    Valid and invalid controls of the comparator (no prototype edits to the compiler):
      V1_valid_accept_cc_vs_cc:                    arm A vs arm A on c-testsuite/00001.c -> MUST PASS
      V2_valid_reject_cc_vs_cc:                    arm A vs arm A on synthetic bad_missing_hdr.c -> MUST PASS
      V3_valid_accept_opt_vs_opt:                  arm B vs arm B on corpus/sqlite/shell.c -> MUST PASS
      I1a_1byte_corrupt_object_despite_exit0:      1-byte-flipped object, exit 0 -> MUST FAIL (obj:DIFF)
      I1b_stale_wrong_valid_elf_despite_exit0:     valid ELF from 00004.c substituted for 00001.c, exit 0 -> MUST FAIL (obj:DIFF)
                                                   (00004.c stays distinct from 00001.c at both -O0 and -O2; 00003.c constant-folds at -O2)
      I2_missing_object_despite_exit0:             wrapper exits 0 without writing out.o -> MUST FAIL (harness_error)
      I3_preexisting_stale_output_refused:         stale out.o present before spawn -> MUST FAIL (rc=-999 harness_error)
      I4_diag_only_diff_on_accept:                 extra 1-line warning on stderr, identical .o -> MUST FAIL (substantive)
      I5a_diag_only_diff_on_reject:                1-token stderr edit on synthetic bad_missing_hdr.c -> MUST FAIL (substantive)
      I5b_diag_prefix_only_diff_not_normalized:    symmetric buster-cc: <-> buster-opt: prefix diff on -m32 rejection -> MUST FAIL (prefix_only)
      I6_stdout_only_diff_on_accept:               1 extra byte on stdout, identical .o/stderr -> MUST FAIL (stdout_diff)
      I7_both_arms_die_same_signal_sigsegv:        both wrappers die via SIGSEGV (rc=-11) -> MUST FAIL (harness_error)
      I8_both_arms_abnormal_exit_139:              both wrappers exit 139 (shell signal code) -> MUST FAIL (harness_error)
      I9_both_arms_silent_exit1_no_diag:           both wrappers exit 1 with empty stdout/stderr -> MUST FAIL (harness_error)
      I10_whole_run_valid_elf_mismatch_exits_1:    aggregation with 1 valid-ELF mismatch + controls PASS -> exit 1
      I11_whole_run_diag_mismatch_exits_1:         aggregation with 1 diag-only mismatch + controls PASS -> exit 1
      I12_whole_run_signal_crash_exits_2:          aggregation where both arms die via SIGSEGV + controls PASS -> exit 2
      I13_missing_or_relative_corpus_source_is_harness_err: missing/relative corpus source -> MUST FAIL (harness_error)
      I14_whole_run_missing_corpus_source_exits_2: aggregation with missing corpus source -> exit 2
    """
    os.makedirs(ctrl_root, exist_ok=True)
    wrappers_dir = os.path.join(ctrl_root, "wrappers")
    os.makedirs(wrappers_dir, exist_ok=True)

    def make_wrapper(name: str, body: str, shebang: str = "#!/usr/bin/env bash\nset -euo pipefail\n") -> str:
        p = os.path.join(wrappers_dir, name)
        with open(p, "w", encoding="utf-8") as f:
            f.write(shebang + body + "\n")
        os.chmod(p, 0o755)
        return p

    w_wrong_obj = make_wrapper("wrong_obj.sh", f'''
"{bin_a}" "$@"
python3 -c '
p = "out.o"
d = bytearray(open(p, "rb").read())
d[-1] ^= 0x01
open(p, "wb").write(d)
'
''')
    other_src = os.path.join(inputs_root, "c-testsuite/tests/single-exec/00004.c")
    w_stale_valid_obj = make_wrapper("stale_valid_obj.sh", f'''
"{bin_a}" {OPT_FLAG} -c "{other_src}" -o out.o
''')
    w_missing_obj = make_wrapper("missing_obj.sh", "exit 0")
    w_diag_acc = make_wrapper("diag_acc.sh", f'''
"{bin_a}" "$@"
printf 'out.c:1: warning: synthetic diagnostic-only control\\n' >&2
''')
    w_diag_rej = make_wrapper("diag_rej.sh", f'''
set +e
err=$("{bin_a}" "$@" 2>&1)
rc=$?
printf '%s\\n' "${{err/error:/error: [synthetic-diff]}}" >&2
exit $rc
''')
    w_diag_prefix = make_wrapper("diag_prefix.sh", f'''
set +e
err=$("{bin_a}" "$@" 2>&1)
rc=$?
if printf '%s' "$err" | grep -q 'buster-cc:'; then
    printf '%s\\n' "${{err/buster-cc:/buster-opt:}}" >&2
else
    printf '%s\\n' "${{err/buster-opt:/buster-cc:}}" >&2
fi
exit $rc
''')
    w_stdout_acc = make_wrapper("stdout_acc.sh", f'''
"{bin_a}" "$@"
printf 'x'
''')
    w_die_sigsegv = make_wrapper(
        "die_sigsegv.py",
        "import os, signal\nos.kill(os.getpid(), signal.SIGSEGV)",
        shebang="#!/usr/bin/env python3\n",
    )
    w_exit_139 = make_wrapper("exit_139.sh", "exit 139", shebang="#!/bin/sh\n")
    w_silent_1 = make_wrapper("silent_exit1.sh", "exit 1", shebang="#!/bin/sh\n")

    u_acc = {
        "id": "ctrl_acc", "corpus": "control", "tier": "control", "rel_src": "00001.c",
        "src": os.path.join(inputs_root, "c-testsuite/tests/single-exec/00001.c"),
        "src_sha256": sha256_file(os.path.join(inputs_root, "c-testsuite/tests/single-exec/00001.c")),
        "flags": [],
    }
    u_shell = {
        "id": "ctrl_shell", "corpus": "control", "tier": "control", "rel_src": "shell.c",
        "src": os.path.join(inputs_root, "corpus/sqlite/shell.c"),
        "src_sha256": sha256_file(os.path.join(inputs_root, "corpus/sqlite/shell.c")),
        "flags": [f"-I{os.path.join(inputs_root, 'corpus/sqlite')}"],
    }
    bad_src = os.path.join(ctrl_root, "bad_missing_hdr.c")
    with open(bad_src, "w", encoding="utf-8") as f:
        f.write('#include "nonexistent_7195_header_xyz.h"\nint x;\n')
    u_rej = {
        "id": "ctrl_rej", "corpus": "control", "tier": "control", "rel_src": "bad_missing_hdr.c",
        "src": bad_src, "src_sha256": sha256_file(bad_src), "flags": [],
    }
    u_rej_opt = {
        "id": "ctrl_rej_opt", "corpus": "control", "tier": "control", "rel_src": "00001.c [bad-opt]",
        "src": os.path.join(inputs_root, "c-testsuite/tests/single-exec/00001.c"),
        "src_sha256": sha256_file(os.path.join(inputs_root, "c-testsuite/tests/single-exec/00001.c")),
        "flags": ["-m32"],
    }

    work_base = os.path.join(ctrl_root, "work")
    os.makedirs(work_base, exist_ok=True)

    checks = []

    def check(name: str, expect_match: bool, res: dict, must_contain: str = "", expect_harness: bool = False):
        passed = (
            (res["exact_match"] == expect_match)
            and (res.get("harness_error", False) == expect_harness)
            and (not must_contain or must_contain in res["reasons"])
        )
        checks.append((name, passed, expect_match, res["exact_match"], res["reasons"]))
        status = "PASS" if passed else "FAIL"
        print(
            f"  [control {status}] {name}: expect_match={expect_match} got_match={res['exact_match']} "
            f"expect_harness={expect_harness} got_harness={res.get('harness_error', False)} reasons={res['reasons']}"
        )

    check("V1_valid_accept_cc_vs_cc", True,
          compare_unit({**u_acc, "id": "v1"}, bin_a, bin_a, ctrl_root, False, work_base))
    check("V2_valid_reject_cc_vs_cc", True,
          compare_unit({**u_rej, "id": "v2"}, bin_a, bin_a, ctrl_root, False, work_base))
    check("V3_valid_accept_opt_vs_opt", True,
          compare_unit({**u_shell, "id": "v3"}, bin_b, bin_b, ctrl_root, False, work_base))
    r_i1a = compare_unit({**u_acc, "id": "i1a"}, bin_a, w_wrong_obj, ctrl_root, False, work_base)
    check("I1a_1byte_corrupt_object_despite_exit0", False, r_i1a, "obj:DIFF:")
    r_i1b = compare_unit({**u_acc, "id": "i1b"}, bin_a, w_stale_valid_obj, ctrl_root, False, work_base)
    check("I1b_stale_wrong_valid_elf_despite_exit0", False, r_i1b, "obj:DIFF:")
    check("I2_missing_object_despite_exit0", False,
          compare_unit({**u_acc, "id": "i2"}, bin_a, w_missing_obj, ctrl_root, False, work_base),
          "exit 0 without regular non-empty object", expect_harness=True)

    stale_dir = os.path.join(work_base, "i3_stale")
    os.makedirs(stale_dir, exist_ok=True)
    with open(os.path.join(stale_dir, "out.o"), "wb") as f:
        f.write(b"STALE_OBJECT_BYTES")
    r_stale = run_one_arm(bin_a, [OPT_FLAG, "-c", u_acc["src"], "-o", "out.o"], stale_dir, "out.o", "")
    i3_ok = "pre-existing stale output before spawn" in r_stale["harness_error"] and r_stale["rc"] == -999
    checks.append(("I3_preexisting_stale_output_refused", i3_ok, False, not i3_ok, r_stale["harness_error"]))
    print(f"  [control {'PASS' if i3_ok else 'FAIL'}] I3_preexisting_stale_output_refused: rc={r_stale['rc']} err={r_stale['harness_error']}")
    shutil.rmtree(stale_dir, ignore_errors=True)

    r_i4 = compare_unit({**u_acc, "id": "i4"}, bin_a, w_diag_acc, ctrl_root, False, work_base)
    check("I4_diag_only_diff_on_accept", False, r_i4, "stderr_diff(substantive)")
    check("I5a_diag_only_diff_on_reject", False,
          compare_unit({**u_rej, "id": "i5a"}, bin_a, w_diag_rej, ctrl_root, False, work_base), "stderr_diff(substantive)")
    check("I5b_diag_prefix_only_diff_not_normalized", False,
          compare_unit({**u_rej_opt, "id": "i5b"}, bin_a, w_diag_prefix, ctrl_root, False, work_base),
          "stderr_diff(driver_or_fatal_prefix_only)")
    check("I6_stdout_only_diff_on_accept", False,
          compare_unit({**u_acc, "id": "i6"}, bin_a, w_stdout_acc, ctrl_root, False, work_base), "stdout_diff")

    r_i7 = compare_unit({**u_acc, "id": "i7"}, w_die_sigsegv, w_die_sigsegv, ctrl_root, False, work_base)
    check("I7_both_arms_die_same_signal_sigsegv", False, r_i7, "killed by signal 11", expect_harness=True)
    r_i8 = compare_unit({**u_acc, "id": "i8"}, w_exit_139, w_exit_139, ctrl_root, False, work_base)
    check("I8_both_arms_abnormal_exit_139", False, r_i8, "abnormal/shell exit code 139", expect_harness=True)
    r_i9 = compare_unit({**u_acc, "id": "i9"}, w_silent_1, w_silent_1, ctrl_root, False, work_base)
    check("I9_both_arms_silent_exit1_no_diag", False, r_i9, "abnormal silent non-zero exit 1", expect_harness=True)

    # Aggregation exit-code controls with controls_ok=True
    rc10, msg10 = decide_overall_exit([r_i1b], True)
    ok10 = rc10 == EXIT_MISMATCH
    checks.append(("I10_whole_run_valid_elf_mismatch_exits_1", ok10, False, False, msg10))
    print(f"  [control {'PASS' if ok10 else 'FAIL'}] I10_whole_run_valid_elf_mismatch_exits_1: rc={rc10} (expect 1) {msg10}")

    rc11, msg11 = decide_overall_exit([r_i4], True)
    ok11 = rc11 == EXIT_MISMATCH
    checks.append(("I11_whole_run_diag_mismatch_exits_1", ok11, False, False, msg11))
    print(f"  [control {'PASS' if ok11 else 'FAIL'}] I11_whole_run_diag_mismatch_exits_1: rc={rc11} (expect 1) {msg11}")

    rc12, msg12 = decide_overall_exit([r_i7], True)
    ok12 = rc12 == EXIT_HARNESS_FAULT
    checks.append(("I12_whole_run_signal_crash_exits_2", ok12, False, False, msg12))
    print(f"  [control {'PASS' if ok12 else 'FAIL'}] I12_whole_run_signal_crash_exits_2: rc={rc12} (expect 2) {msg12}")

    u_rel_missing = {
        "id": "i13_missing_corpus_src",
        "corpus": "ctrl",
        "tier": "gate",
        "rel_src": "./src/samples/does_not_exist.c",
        "src": "./src/samples/does_not_exist.c",
        "src_sha256": "0" * 64,
        "flags": [],
    }
    r_i13 = compare_unit(u_rel_missing, bin_a, bin_a, ctrl_root, False, work_base, corpus_mode=True)
    check("I13_missing_or_relative_corpus_source_is_harness_err", False, r_i13, "cannot_open_corpus_source", expect_harness=True)
    rc13, msg13 = decide_overall_exit([r_i13], True)
    ok13 = rc13 == EXIT_HARNESS_FAULT
    checks.append(("I14_whole_run_missing_corpus_source_exits_2", ok13, False, False, msg13))
    print(f"  [control {'PASS' if ok13 else 'FAIL'}] I14_whole_run_missing_corpus_source_exits_2: rc={rc13} (expect 2) {msg13}")

    all_ok = all(c[1] for c in checks)
    print(f"=== CONTROLS OVERALL: {'PASS' if all_ok else 'FAIL'} ({sum(1 for c in checks if c[1])}/{len(checks)}) ===")
    return all_ok


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=".")
    ap.add_argument("--inputs", required=True)
    ap.add_argument("--cc", required=True)
    ap.add_argument("--opt", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--controls-only", action="store_true")
    ap.add_argument("--reaggregate", help="Read-only re-aggregation of saved results_{no_w,with_w}.tsv in DIR")
    ap.add_argument("--skip-controls", action="store_true")
    ap.add_argument("--external-controls-ref", default="", help="Reference to external 17/17 control run when --skip-controls is used")
    ap.add_argument("--only-ids", help="Comma-separated unit IDs to run (for targeted fault verification)")
    ap.add_argument("--opt-flag", default="-O0", help="Optimization flag passed to both drivers (default -O0)")
    ap.add_argument("--stage0-ref", default="", help="Stage 0 results directory for independent 424x2 401/23 & hash cross-check")
    args = ap.parse_args()
    global OPT_FLAG
    OPT_FLAG = args.opt_flag
    args.repo = os.path.abspath(args.repo)
    args.inputs = os.path.abspath(args.inputs)
    args.cc = os.path.abspath(args.cc)
    args.opt = os.path.abspath(args.opt)
    args.out = os.path.abspath(args.out)
    if args.reaggregate:
        args.reaggregate = os.path.abspath(args.reaggregate)
    if args.stage0_ref:
        args.stage0_ref = os.path.abspath(args.stage0_ref)

    if args.controls_only:
        os.makedirs(args.out, exist_ok=True)
        ok = run_controls(args.cc, args.opt, args.inputs, os.path.join(args.out, "controls"))
        sys.exit(EXIT_OK if ok else EXIT_HARNESS_FAULT)

    if args.reaggregate:
        all_rows = []
        for mode_tag in ("no_w", "with_w"):
            tsv_path = os.path.join(args.reaggregate, f"results_{mode_tag}.tsv")
            if not os.path.exists(tsv_path):
                print(f"ERROR: missing saved table {tsv_path}", file=sys.stderr)
                sys.exit(EXIT_HARNESS_FAULT)
            with open(tsv_path, encoding="utf-8") as f:
                rows = [evaluate_row_from_tsv(r) for r in csv.DictReader(f, delimiter="\t")]
            summarize(rows, f"reaggregate:{mode_tag}")
            all_rows.extend(rows)
        ctrl_ok = not args.skip_controls
        if not args.skip_controls:
            os.makedirs(args.out, exist_ok=True)
            print("\n=== RUNNING COMPARATOR CONTROLS ===")
            ctrl_ok = run_controls(args.cc, args.opt, args.inputs, os.path.join(args.out, "controls"))
        code, verdict = decide_overall_exit(all_rows, ctrl_ok, controls_skipped=args.skip_controls, ext_ctrl_ref=args.external_controls_ref)
        if args.stage0_ref:
            s0_ok, s0_msg = cross_check_stage0(all_rows, args.stage0_ref, require_full_424=not bool(args.only_ids))
            print(f"Stage 0 independent cross-check: {s0_msg}")
            if not s0_ok:
                code = EXIT_HARNESS_FAULT
                verdict = f"HARNESS_FAULT(stage0_crosscheck={s0_msg}; prior={verdict})"
        print(f"\n=== OVERALL VERDICT: exit={code} {verdict} ===")
        sys.exit(code)

    os.makedirs(args.out, exist_ok=True)
    prep_root = os.path.join(args.out, "prep")
    units, prep_hashes = discover_units(args.repo, args.inputs, prep_root)
    if args.only_ids:
        want = {x.strip() for x in args.only_ids.split(",") if x.strip()}
        units = [u for u in units if u["id"] in want]
    print(f"Discovered {len(units)} total unit invocations across 6 projects:")
    counts = {}
    for u in units:
        counts[(u["corpus"], u["tier"])] = counts.get((u["corpus"], u["tier"]), 0) + 1
    for (c, t), n in sorted(counts.items()):
        print(f"  {c:12s} {t:10s}: {n}")

    meta = {
        "cc": args.cc,
        "cc_sha256": sha256_file(args.cc),
        "opt": args.opt,
        "opt_sha256": sha256_file(args.opt),
        "opt_flag": args.opt_flag,
        "inputs": args.inputs,
        "prep_hashes": prep_hashes,
        "unit_count": len(units),
    }
    with open(os.path.join(args.out, "meta.json"), "w", encoding="utf-8") as f:
        json.dump(meta, f, indent=2)

    all_rows = []
    work_base = tempfile.mkdtemp(prefix="cmp7195_", dir=args.out)
    try:
        for with_w in (False, True):
            mode_tag = "with_w" if with_w else "no_w"
            rows = []
            with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as ex:
                futs = [
                    ex.submit(compare_unit, u, args.cc, args.opt, args.out, with_w, work_base)
                    for u in units
                ]
                for fut in futs:
                    rows.append(fut.result())
            rows.sort(key=lambda r: (r["corpus"], r["tier"], r["rel_src"]))
            write_tsv(os.path.join(args.out, f"results_{mode_tag}.tsv"), rows)
            summarize(rows, mode_tag)
            all_rows.extend(rows)
    finally:
        shutil.rmtree(work_base, ignore_errors=True)

    ctrl_ok = not args.skip_controls
    if not args.skip_controls:
        print("\n=== RUNNING COMPARATOR CONTROLS ===")
        ctrl_ok = run_controls(args.cc, args.opt, args.inputs, os.path.join(args.out, "controls"))

    code, verdict = decide_overall_exit(all_rows, ctrl_ok, controls_skipped=args.skip_controls, ext_ctrl_ref=args.external_controls_ref)
    if args.stage0_ref:
        s0_ok, s0_msg = cross_check_stage0(all_rows, args.stage0_ref, require_full_424=not bool(args.only_ids))
        print(f"Stage 0 independent cross-check: {s0_msg}")
        if not s0_ok:
            code = EXIT_HARNESS_FAULT
            verdict = f"HARNESS_FAULT(stage0_crosscheck={s0_msg}; prior={verdict})"
    print(f"\n=== OVERALL VERDICT: exit={code} {verdict} ===")
    sys.exit(code)


if __name__ == "__main__":
    main()
