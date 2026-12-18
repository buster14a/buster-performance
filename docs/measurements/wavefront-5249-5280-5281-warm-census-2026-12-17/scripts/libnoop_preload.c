#define _GNU_SOURCE
#include <dlfcn.h>
#include <spawn.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#ifdef WITH_DLSYM_SHIM
typedef int (*fn_posix_spawn_t)(pid_t*, const char*, const posix_spawn_file_actions_t*, const posix_spawnattr_t*, char* const[], char* const[]);
typedef int (*fn_posix_spawnp_t)(pid_t*, const char*, const posix_spawn_file_actions_t*, const posix_spawnattr_t*, char* const[], char* const[]);
typedef int (*fn_execve_t)(const char*, char* const[], char* const[]);
typedef pid_t (*fn_waitpid_t)(pid_t, int*, int);

static fn_posix_spawn_t real_posix_spawn_fn;
static fn_posix_spawnp_t real_posix_spawnp_fn;
static fn_execve_t real_execve_fn;
static fn_waitpid_t real_waitpid_fn;

__attribute__((constructor))
static void wf_shim_init(void)
{
    real_posix_spawn_fn = (fn_posix_spawn_t)dlsym(RTLD_NEXT, "posix_spawn");
    real_posix_spawnp_fn = (fn_posix_spawnp_t)dlsym(RTLD_NEXT, "posix_spawnp");
    real_execve_fn = (fn_execve_t)dlsym(RTLD_NEXT, "execve");
    real_waitpid_fn = (fn_waitpid_t)dlsym(RTLD_NEXT, "waitpid");
}

int posix_spawn(pid_t* pid, const char* path, const posix_spawn_file_actions_t* fa,
                const posix_spawnattr_t* attr, char* const argv[], char* const envp[])
{
    if (real_posix_spawn_fn == NULL)
    {
        real_posix_spawn_fn = (fn_posix_spawn_t)dlsym(RTLD_NEXT, "posix_spawn");
    }
    return real_posix_spawn_fn(pid, path, fa, attr, argv, envp);
}

int posix_spawnp(pid_t* pid, const char* file, const posix_spawn_file_actions_t* fa,
                 const posix_spawnattr_t* attr, char* const argv[], char* const envp[])
{
    if (real_posix_spawnp_fn == NULL)
    {
        real_posix_spawnp_fn = (fn_posix_spawnp_t)dlsym(RTLD_NEXT, "posix_spawnp");
    }
    return real_posix_spawnp_fn(pid, file, fa, attr, argv, envp);
}

int execve(const char* pathname, char* const argv[], char* const envp[])
{
    if (real_execve_fn == NULL)
    {
        real_execve_fn = (fn_execve_t)dlsym(RTLD_NEXT, "execve");
    }
    return real_execve_fn(pathname, argv, envp);
}

pid_t waitpid(pid_t pid, int* status, int options)
{
    if (real_waitpid_fn == NULL)
    {
        real_waitpid_fn = (fn_waitpid_t)dlsym(RTLD_NEXT, "waitpid");
    }
    return real_waitpid_fn(pid, status, options);
}
#else
void wf_noop_preload_anchor(void);
void wf_noop_preload_anchor(void) {}
#endif
