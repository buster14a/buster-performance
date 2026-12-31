# issue: 6575
# on: cc O2
# what: a -D definition longer than 1,023 bytes silently loses its end and gives wrong code
. "$LIB"
cat > a.c <<'E'
int main(void) { return VALUE; }
E
value=1
i=0
while [ $i -lt 508 ]; do
    value="${value}+0"
    i=$((i+1))
done
value="${value}+6"
same a.c -- "-DVALUE=$value"
