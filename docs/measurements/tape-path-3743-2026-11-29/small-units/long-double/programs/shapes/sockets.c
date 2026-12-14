#define _GNU_SOURCE
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
int main(void)
{
    int pair[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, pair) != 0) return 1;
    struct sockaddr_in in4; memset(&in4, 0, sizeof(in4)); in4.sin_family = AF_INET; in4.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int s = socket(AF_INET, SOCK_STREAM, 0);
    int b = bind(s, (struct sockaddr*)&in4, sizeof(in4));
    struct sockaddr_in got; socklen_t length = sizeof(got);
    int n = getsockname(s, (struct sockaddr*)&got, &length);
    int l = listen(s, 4);
    int c = socket(AF_INET, SOCK_STREAM, 0);
    int k = connect(c, (struct sockaddr*)&got, sizeof(got));
    struct sockaddr_storage peer; socklen_t peer_length = sizeof(peer);
    int a = accept(s, (struct sockaddr*)&peer, &peer_length);
    char buffer[8] = { 0 };
    long w = sendto(c, "tape", 4, 0, (struct sockaddr*)0, 0);
    long r = recvfrom(a, buffer, 4, 0, (struct sockaddr*)0, (socklen_t*)0);
    int status = 0;
    pid_t child = fork();
    if (child == 0) _exit(7);
    waitpid(child, &status, 0);
    printf("%d %d %d %d %d %ld %ld %s %d %d %d\n", b, n, l, k, a >= 0, w, r, buffer, got.sin_family == AF_INET, ntohs(got.sin_port) != 0, WEXITSTATUS(status));
    close(a); close(c); close(s); close(pair[0]); close(pair[1]);
    return 0;
}
