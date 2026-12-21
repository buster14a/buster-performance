#!/usr/bin/env python3
"""Kernel cycles of a compile by the reason the kernel was entered (buster#5673).
Scales each bucket's share of the kernel samples (kbucket's output) to perf stat's kernel cycles.
usage: bucket_sum.py BUCKETS.tsv STAT.csv [--top N]"""
import sys, re, collections

def stat(path):
    out = {}
    for line in open(path):
        p = line.strip().split(',')
        if len(p) > 3 and p[0] and not p[0].startswith('#'):
            try:
                out[p[2]] = float(p[0])
            except ValueError:
                pass
    return out

WORK = [
    ('zeroing pages (clear_page_erms)', r'^clear_page_erms$|^clear_page|^folio_zero|^__pi_memset$|^memset_orig$|^clear_user|^rep_stos'),
    ('copying (to or from user, page copies)', r'copy_to_iter|copy_from_iter|copy_page|_copy_to_user|_copy_from_user|copy_user|rep_movs|copy_mc|memcpy|strncpy_from_user'),
    ('page allocator and free lists', r'get_page_from_freelist|alloc_frozen_pages|rmqueue|alloc_pages|free_unref|free_frozen|free_pcppages|__free_pages|prep_new_page|post_alloc|free_pages_prepare|__free_one_page|zone_watermark|folios_put|free_unref_folios|__folio_put|release_pages|free_pages_and_swap|pcp'),
    ('memory-cgroup and accounting', r'memcg|mem_cgroup|charge|obj_cgroup|mod_lruvec|mod_node|lruvec_stat|__mod_|count_memcg|vm_event|percpu_counter|acct_|account'),
    ('page tables, rmap, LRU', r'pte|pmd|pud|p4d|pgd|rmap|lru|zap_|unmap_|tlb|folio_add|folio_remove|set_pte|mm_counter|pgtable|page_table|vm_normal|folio_batch|free_pgd|free_pgtables'),
    ('VMA and address-space bookkeeping', r'^mas_|maple|vma_|^vm_area|mmap_region|do_mmap|vm_mmap|unmapped_area|madvise|mm_populate|get_user_pages|populate_vma|follow_page|faultin|exit_mmap|dup_mm|mmput|lock_vma|vms_'),
    ('page cache lookup and file mapping', r'filemap|xas_|xa_|next_uptodate|folio_|page_cache|shmem|readahead|mapping_'),
    ('path lookup and dentries', r'd_lookup|lookup|walk_component|link_path|path_|dput|dget|lockref|legitimize|inode_permission|permission|getname|putname|filename|d_alloc|d_|may_open|complete_walk|terminate_walk|step_into|try_to_unlazy|nd_|vfs_statx|vfs_getattr|getattr|cp_new_stat|statx'),
    ('opening and closing files', r'do_dentry_open|vfs_open|alloc_empty_file|init_file|alloc_fd|fd_install|fput|filp_|file_|close|fdget|fdput|security_file|fsnotify|ima_|apparmor|bpf_|selinux|lsm|locks_|eventpoll|task_work|file_close|pick_file|__fget|expand_files'),
    ('directory reading', r'readdir|filldir|iterate_dir|verify_dirent|btrfs_filldir|dir_emit'),
    ('filesystem (btrfs, tmpfs) internals', r'btrfs|shmem|simple_|generic_|tmpfs|extent|inode|touch_atime|atime|current_time|ktime|timestamp'),
    ('slab allocation', r'kmem_cache|kmalloc|kfree|slab|__kmem|sheaf|kvfree|kvmalloc'),
    ('locks and RCU', r'spin_lock|spin_unlock|spin_trylock|mutex|rwsem|down_read|up_read|down_write|up_write|rcu_|__rcu|osq_|queued_'),
    ('entry, exit and exception plumbing', r'^entry_SYSCALL|^do_syscall_64$|^x64_sys_call$|syscall_|^asm_exc|^exc_page_fault$|do_user_addr_fault|irqentry|^sync_regs$|error_entry|error_return|ret_from|swapgs|restore_regs|fpregs|fpu|native_iret|iret|^handle_mm_fault$|^__handle_mm_fault$|handle_pte_fault|sysret|audit|seccomp|ptrace|context_tracking|^do_fault$|arch_exit|exit_to_user|^__x64_sys|^ksys_|^__do_sys|^do_sys|^vfs_read$|^vfs_write$|rw_verify|^__se_sys'),
    ('exec and process teardown', r'exec|elf|bprm|setup_arg|exit|release_task|wait|signal|sched|mm_release|taskstats|cgroup|put_task|flush_thread|begin_new|de_thread|creds|cred|proc_|pid'),
]

def work_of(leaf):
    for name, rx in WORK:
        if re.search(rx, leaf):
            return name
    return 'other'

def main():
    top = 0
    if '--top' in sys.argv:
        top = int(sys.argv[sys.argv.index('--top') + 1])
    rows = [l.rstrip('\n').split('\t') for l in open(sys.argv[1])]
    st = stat(sys.argv[2])
    ck = st.get('cycles:k', 0.0)
    cu = st.get('cycles:u', 0.0)
    ksamples = sum(int(r[4]) for r in rows if r[0] == 'K')
    usamples = sum(int(r[4]) for r in rows if r[0] == 'U')
    print(f'# perf stat: cycles:u {cu:.0f}, cycles:k {ck:.0f}; samples: user {usamples}, kernel {ksamples} (kernel share of samples {ksamples / max(1, ksamples + usamples):.4f}, of cycles {ck / max(1.0, ck + cu):.4f})')
    entry = collections.Counter()
    work = collections.Counter()
    entry_work = collections.Counter()
    leaves = collections.Counter()
    for r in rows:
        if r[0] != 'K':
            continue
        bucket, kind, leaf, n = r[1], r[2], r[3], int(r[4])
        if bucket == 'fault':
            key = f'page fault: {kind if kind != "-" else "entry and lookup only"}'
            group = 'fault ' + (kind if kind != '-' else 'entry')
        elif bucket.startswith('sys:'):
            key = bucket[4:] + (f' [{kind}]' if kind != '-' else '')
        else:
            key = bucket
        entry[key] += n
        w = work_of(leaf)
        work[w] += n
        entry_work[(key, w)] += n
        leaves[(key, leaf)] += n
    scale = ck / max(1, ksamples)
    print('# kernel cycles by entry')
    for k, n in entry.most_common():
        print(f'entry\t{n}\t{n / ksamples:.4f}\t{n * scale:.0f}\t{k}')
    print('# kernel cycles by the work done')
    for k, n in work.most_common():
        print(f'work\t{n}\t{n / ksamples:.4f}\t{n * scale:.0f}\t{k}')
    if top:
        print('# leaves')
        for (k, leaf), n in leaves.most_common(top):
            print(f'leaf\t{n}\t{n / ksamples:.4f}\t{n * scale:.0f}\t{k}\t{leaf}')
    print('# user cycles by function (top 25)')
    us = collections.Counter()
    for r in rows:
        if r[0] == 'U':
            us[r[1]] += int(r[4])
    uscale = cu / max(1, usamples)
    for k, n in us.most_common(25):
        print(f'user\t{n}\t{n / max(1, usamples):.4f}\t{n * uscale:.0f}\t{k}')

if __name__ == "__main__":
    main()
