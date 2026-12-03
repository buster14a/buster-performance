struct Row {
    unsigned key;
    unsigned char data[RECORD_BYTES - sizeof(unsigned)];
};
void merge_runs(struct Row *, const struct Row *, unsigned, const struct Row *, unsigned);
void gather_rows(struct Row *, const struct Row *, const unsigned *, unsigned);
