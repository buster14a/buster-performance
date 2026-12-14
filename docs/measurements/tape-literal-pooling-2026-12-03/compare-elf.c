#include <elf.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Object {
    unsigned char *bytes;
    size_t size;
    const Elf64_Ehdr *header;
    const Elf64_Shdr *sections;
    const char *names;
};
static int open_object(const char *path, struct Object *o)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) { return 0; }
    long size=ftell(f);
    if (size<(long)sizeof(Elf64_Ehdr) || fseek(f,0,SEEK_SET)) { fclose(f); return 0; }
    o->size=(size_t)size;
    o->bytes=malloc(o->size);
    if (!o->bytes || fread(o->bytes,o->size,1,f)!=1 || fclose(f)) { return 0; }
    o->header=(const Elf64_Ehdr *)o->bytes;
    const Elf64_Ehdr *h=o->header;
    if (memcmp(h->e_ident,ELFMAG,SELFMAG) || h->e_ident[EI_CLASS]!=ELFCLASS64 || h->e_shentsize!=sizeof(Elf64_Shdr) ||
        h->e_shstrndx>=h->e_shnum || h->e_shoff>o->size || (uint64_t)h->e_shnum*h->e_shentsize>o->size-h->e_shoff) { return 0; }
    o->sections=(const Elf64_Shdr *)(o->bytes+h->e_shoff);
    for (unsigned i=0;i<h->e_shnum;++i) {
        const Elf64_Shdr *s=o->sections+i;
        if (s->sh_type!=SHT_NOBITS && (s->sh_offset>o->size || s->sh_size>o->size-s->sh_offset)) { return 0; }
    }
    o->names=(const char *)o->bytes+o->sections[h->e_shstrndx].sh_offset;
    return 1;
}
static const char *name(const struct Object *o, unsigned i) { return o->names+o->sections[i].sh_name; }
int main(int argc,char **argv)
{
    struct Object a={0}, b={0};
    if (argc!=4 || !open_object(argv[2],&a) || !open_object(argv[3],&b) || a.header->e_shnum!=b.header->e_shnum) { return 2; }
    unsigned strings=0, text=0;
    for (unsigned i=1;i<a.header->e_shnum;++i) {
        if (strcmp(name(&a,i),name(&b,i))) { return 2; }
        if (!strcmp(name(&a,i),".rodata.str1.1")) { strings=i; }
        if (!strcmp(name(&a,i),".text")) { text=i; }
    }
    unsigned changes=0, references=0;
    for (unsigned i=1;i<a.header->e_shnum;++i) {
        const Elf64_Shdr *s=a.sections+i,*t=b.sections+i;
        if (s->sh_type!=t->sh_type || s->sh_flags!=t->sh_flags || s->sh_link!=t->sh_link || s->sh_info!=t->sh_info ||
            s->sh_addralign!=t->sh_addralign || s->sh_entsize!=t->sh_entsize) { return 3; }
        if (i==strings) { continue; }
        if (s->sh_size!=t->sh_size) { fprintf(stderr,"%s: %s changed size\n",argv[1],name(&a,i)); return 4; }
        const unsigned char *x=a.bytes+s->sh_offset, *y=b.bytes+t->sh_offset;
        if (s->sh_type==SHT_NOBITS) { continue; }
        if (s->sh_type!=SHT_RELA) {
            if (memcmp(x,y,s->sh_size)) { fprintf(stderr,"%s: %s changed bytes\n",argv[1],name(&a,i)); return 5; }
            continue;
        }
        const Elf64_Rela *rx=(const Elf64_Rela *)x,*ry=(const Elf64_Rela *)y;
        if (s->sh_link>=a.header->e_shnum || s->sh_entsize!=sizeof(Elf64_Rela)) { return 6; }
        const Elf64_Shdr *symtab=a.sections+s->sh_link;
        const Elf64_Sym *symbols=(const Elf64_Sym *)(a.bytes+symtab->sh_offset);
        for (size_t j=0;j<s->sh_size/sizeof(*rx);++j) {
            if (rx[j].r_offset!=ry[j].r_offset || rx[j].r_info!=ry[j].r_info) { return 7; }
            size_t k=ELF64_R_SYM(rx[j].r_info);
            if (k>=symtab->sh_size/sizeof(*symbols)) { return 7; }
            int literal=strings && symbols[k].st_shndx==strings;
            references+=(unsigned)literal;
            if (rx[j].r_addend!=ry[j].r_addend) {
                if (!literal) { return 8; }
                ++changes;
            }
        }
    }
    printf("%s\t%zu\t%zu\t%lu\t%lu\t%lu\t%u\t%u\t%d\n",argv[1],a.size,b.size,
        (unsigned long)a.sections[strings].sh_size,(unsigned long)b.sections[strings].sh_size,
        (unsigned long)a.sections[text].sh_size,references,changes,a.size==b.size && !memcmp(a.bytes,b.bytes,a.size));
    free(a.bytes); free(b.bytes);
    return 0;
}
