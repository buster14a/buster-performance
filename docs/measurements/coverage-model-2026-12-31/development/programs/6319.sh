# issue: 6319
# on: cc O2
# what: a call in a constant-false if branch leaves no undefined symbol
. "$LIB"
cat > a.c <<'E'
#define HAVE_PIDFD 0
int open_pidfd(int pid);
int main(void)
{
    int fd = -1;
    if (HAVE_PIDFD)
    {
        fd = open_pidfd(1);
    }
    return fd != -1;
}
E
undefined_like_clang a.c
