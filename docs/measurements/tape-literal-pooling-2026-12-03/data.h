#ifndef BUSTER_LITERAL_SAMPLE_H
#define BUSTER_LITERAL_SAMPLE_H
enum { rows = 16384, width = 96 };
static unsigned value(unsigned id, unsigned byte)
{
    if (byte==38) { return 0; }
    if (byte>=40 && byte<48) { return 'A'+((id>>((byte-40)*2))&3u); }
    if (byte>=84 && byte<92) { return 'k'+((id>>((byte-84)*2))&3u); }
    return 'a'+(byte*13u+7u)%26u;
}
#endif
