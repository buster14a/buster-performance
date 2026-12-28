// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Local startup test. Build from the repository root with clang -O2 -Isrc -I. stall-test.c -o stall-test.
// Run ./stall-test /absolute/path/to/buster-ld. The two failed pings use part of the same 30 seconds.
#define main daemon_suite_main
#include "src/tests/linker/daemon.c"
#undef main

int main(int argc, char** argv)
{
    if (argc > 1 && strcmp(argv[1], "--ping") == 0)
    {
        execv(getenv("TEST_PING_LD"), argv);
        return 2;
    }
    if (argc > 1 && strcmp(argv[1], "--daemon") == 0)
    {
        struct sockaddr_un address = { .sun_family = AF_UNIX };
        snprintf(address.sun_path, sizeof(address.sun_path), "%s", argv[3]);
        int fd = socket(AF_UNIX, SOCK_STREAM, 0);
        if (fd < 0 || bind(fd, (struct sockaddr*)&address, sizeof(address)) || listen(fd, 8)) return 3;
        for (int i = 0; i < 3; i++)
        {
            int client = accept(fd, NULL, NULL);
            DaemonWireRequest request = { 0 };
            if (client < 0 || recv(client, &request, sizeof(request), MSG_WAITALL) != sizeof(request) ||
                request.kind != DAEMON_REQ_PING || request.magic != BUSTER_LD_MAGIC) return 4;
            if (i == 2)
            {
                close(open("silent", O_WRONLY | O_CREAT, 0600));
                for (;;) pause();
            }
            sleep(1);
            close(client);
        }
        return 5;
    }
    if (argc != 2 || setenv("TEST_PING_LD", argv[1], 1)) return 6;
    DaemonTest test = { .ld = realpath(argv[0], NULL), .directory = "/tmp/buster-quiet-XXXXXX" };
    if (!test.ld || !mkdtemp(test.directory)) return 7;
    snprintf(test.socket, sizeof(test.socket), "%s/s", test.directory);
    int64_t start = daemon_test_now();
    bool ok = daemon_test_start(&test, NULL);
    double seconds = (daemon_test_now() - start) / 1e9;
    bool reaped = waitpid(-1, NULL, WNOHANG) == -1 && errno == ECHILD;
    char path[600];
    snprintf(path, sizeof(path), "%s/silent", test.directory);
    bool third = unlink(path) == 0;
    snprintf(path, sizeof(path), "%s/daemon.log", test.directory);
    unlink(path);
    bool clean = rmdir(test.directory) == 0;
    printf("ready=%d third_ping_reached=%d no_children=%d socket_removed=%d elapsed_s=%.4f\n", ok, third, reaped, clean, seconds);
    free((void*)test.ld);
    return ok || !third || !reaped || !clean || seconds < 29.99 || seconds > 31.0;
}
