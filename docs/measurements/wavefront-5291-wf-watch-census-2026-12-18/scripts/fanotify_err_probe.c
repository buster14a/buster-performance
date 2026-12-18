#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/fanotify.h>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    if (argc < 2) return 2;
    FILE* f = fopen(argv[1], "r");
    if (f == NULL) return 1;
    int fd = fanotify_init(FAN_CLASS_NOTIF | FAN_REPORT_DFID_NAME | FAN_NONBLOCK | FAN_CLOEXEC, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
    {
        printf("init failed: %d (%s)\n", errno, strerror(errno));
        fclose(f);
        return 1;
    }
    const uint64_t mask = FAN_CLOSE_WRITE | FAN_MOVED_TO | FAN_CREATE | FAN_DELETE | FAN_MOVED_FROM | FAN_EVENT_ON_CHILD | FAN_ONDIR;
    char line[PATH_MAX];
    int ok = 0;
    int fail = 0;
    while (fgets(line, sizeof(line), f) != NULL)
    {
        size_t len = strlen(line);
        while (len > 0u && (line[len - 1u] == '\n' || line[len - 1u] == '\r')) line[--len] = '\0';
        if (len == 0u) continue;
        errno = 0;
        int r = fanotify_mark(fd, FAN_MARK_ADD, mask, AT_FDCWD, line);
        int e = (r < 0) ? errno : 0;
        if (r == 0)
        {
            ok += 1;
        }
        else
        {
            fail += 1;
            struct stat st;
            struct statfs sfs;
            memset(&st, 0, sizeof(st));
            memset(&sfs, 0, sizeof(sfs));
            (void)stat(line, &st);
            (void)statfs(line, &sfs);
            if (fail <= 15)
            {
                printf("FAN_FAIL\terrno=%d(%s)\tuid=%u\tmode=%o\tdev=%lu\tfsid=%08x:%08x\tpath=%s\n",
                       e, strerror(e), (unsigned)st.st_uid, (unsigned)(st.st_mode & 07777u),
                       (unsigned long)st.st_dev,
                       (unsigned)sfs.f_fsid.__val[0], (unsigned)sfs.f_fsid.__val[1], line);
            }
        }
    }
    printf("FAN_SUMMARY\tok=%d\tfail=%d\n", ok, fail);
    close(fd);
    fclose(f);
    return 0;
}
