void good(void) { goto target; target: ; }
void bad(void) {
  goto missing;
  goto absent;
}
