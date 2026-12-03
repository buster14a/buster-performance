// Compare Buster-produced ELF64 x86-64 relocatables. The section order and symbol indices are stable across this change.
#include <elf.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct {
    const unsigned char *bytes;
    size_t size;
    const Elf64_Ehdr *header;
    const Elf64_Shdr *sections;
    const Elf64_Sym *symbols;
    size_t count;
    const char *names, *section_names;
} Object;

static void require(bool test, const char *message)
{
    if (!test) { fprintf(stderr, "ELF comparison failed at %s\n", message); exit(2); }
}

static Object load(const char *name)
{
    Object obj = {0};
    int fd = open(name, O_RDONLY);
    struct stat st;
    require(fd >= 0 && fstat(fd, &st) == 0 && st.st_size >= (off_t)sizeof(Elf64_Ehdr), name);
    obj.size = (size_t)st.st_size;
    obj.bytes = mmap(NULL, obj.size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    require(obj.bytes != MAP_FAILED, name);
    obj.header = (const void *)obj.bytes;
    const Elf64_Ehdr *h = obj.header;
    require(memcmp(h->e_ident, ELFMAG, SELFMAG) == 0 && h->e_machine == EM_X86_64 && h->e_type == ET_REL &&
            h->e_ident[EI_CLASS] == ELFCLASS64 && h->e_shentsize == sizeof(Elf64_Shdr) && h->e_shstrndx < h->e_shnum &&
            h->e_shoff <= obj.size && h->e_shnum <= (obj.size-h->e_shoff)/sizeof(Elf64_Shdr), name);
    obj.sections = (const void *)(obj.bytes + h->e_shoff);
    for (uint32_t i=0; i<h->e_shnum; ++i) {
        const Elf64_Shdr *s=&obj.sections[i];
        require(s->sh_type == SHT_NOBITS || (s->sh_offset <= obj.size && s->sh_size <= obj.size-s->sh_offset), name);
    }
    obj.section_names=(const char *)obj.bytes + obj.sections[h->e_shstrndx].sh_offset;
    for (uint32_t i=0; i<h->e_shnum; ++i) {
        const Elf64_Shdr *s=&obj.sections[i];
        if (s->sh_type == SHT_SYMTAB) {
            require(s->sh_entsize==sizeof(Elf64_Sym) && s->sh_link<h->e_shnum, name);
            obj.symbols=(const void *)(obj.bytes+s->sh_offset);
            obj.count=s->sh_size/sizeof(Elf64_Sym);
            obj.names=(const char *)obj.bytes+obj.sections[s->sh_link].sh_offset;
        }
    }
    require(obj.symbols!=NULL, name);
    return obj;
}

static uint64_t corresponding_offset(const Object *base, const Object *head, uint32_t section, uint64_t at)
{
    uint64_t offset=at;
    for (size_t i=1;i<base->count;++i) {
        const Elf64_Sym *s=&base->symbols[i];
        if (ELF64_ST_TYPE(s->st_info)==STT_OBJECT && s->st_shndx==section && at>=s->st_value && at-s->st_value<s->st_size) {
            require(head->symbols[i].st_shndx==section, "a relocation source moved to NOBITS");
            offset=head->symbols[i].st_value+at-s->st_value;
            break;
        }
    }
    return offset;
}

static bool same_relocation_target(const Object *base, const Object *head, const Elf64_Rela *before, const Elf64_Rela *after)
{
    size_t bi=ELF64_R_SYM(before->r_info), hi=ELF64_R_SYM(after->r_info);
    require(bi<base->count && hi<head->count, "relocation symbol");
    if (ELF64_R_TYPE(before->r_info)!=ELF64_R_TYPE(after->r_info)) return false;
    const Elf64_Sym *target=&base->symbols[bi];
    if (ELF64_ST_TYPE(target->st_info)==STT_SECTION && before->r_addend>=0 && target->st_shndx<base->header->e_shnum) {
        const char *section=base->section_names+base->sections[target->st_shndx].sh_name;
        if (strcmp(section,".data")==0 || strcmp(section,".bss")==0) {
            uint64_t at=(uint64_t)before->r_addend;
            for (size_t j=1;j<base->count;++j) {
                const Elf64_Sym *x=&base->symbols[j],*y=&head->symbols[j];
                if (ELF64_ST_TYPE(x->st_info)==STT_OBJECT && x->st_shndx==target->st_shndx &&
                    at>=x->st_value && at-x->st_value<x->st_size) {
                    return ELF64_ST_TYPE(head->symbols[hi].st_info)==STT_SECTION &&
                           head->symbols[hi].st_shndx==y->st_shndx && after->r_addend>=0 &&
                           (uint64_t)after->r_addend==y->st_value+at-x->st_value;
                }
            }
        }
    }
    return before->r_info==after->r_info && before->r_addend==after->r_addend;
}

int main(int argc, char **argv)
{
    require(argc==3, "base.o candidate.o");
    Object b=load(argv[1]), h=load(argv[2]);
    require(b.count==h.count && b.header->e_shnum==h.header->e_shnum,"table counts");
    unsigned functions=0,objects=0,moved=0,relocs=0;
    for (size_t i=1;i<b.count;++i) {
        const Elf64_Sym *x=&b.symbols[i], *y=&h.symbols[i];
        const char *name=b.names+x->st_name;
        require(strcmp(name,h.names+y->st_name)==0 && x->st_size==y->st_size && x->st_info==y->st_info && x->st_other==y->st_other,"symbol identity");
        unsigned kind=ELF64_ST_TYPE(x->st_info);
        if (kind!=STT_FUNC && kind!=STT_OBJECT && kind!=STT_TLS) continue;
        if (x->st_shndx==SHN_UNDEF || x->st_shndx>=SHN_LORESERVE) {
            require(x->st_shndx==y->st_shndx,name);
            continue;
        }
        require(x->st_shndx<b.header->e_shnum && y->st_shndx<h.header->e_shnum,name);
        const Elf64_Shdr *xs=&b.sections[x->st_shndx],*ys=&h.sections[y->st_shndx];
        const char *xn=b.section_names+xs->sh_name, *yn=h.section_names+ys->sh_name;
        require(x->st_value<=xs->sh_size && x->st_size<=xs->sh_size-x->st_value && y->st_value<=ys->sh_size && y->st_size<=ys->sh_size-y->st_value,name);
        if (kind==STT_FUNC) ++functions; else ++objects;
        if (strcmp(xn,yn)!=0) {
            require(strcmp(xn,".data")==0 && strcmp(yn,".bss")==0 && ys->sh_type==SHT_NOBITS,name);
            ++moved;
        }
        if (xs->sh_type==SHT_NOBITS) {
            require(ys->sh_type==SHT_NOBITS,name);
        } else if (ys->sh_type==SHT_NOBITS) {
            const unsigned char *source=b.bytes+xs->sh_offset+x->st_value;
            for (uint64_t k=0;k<x->st_size;++k) require(source[k]==0,name);
        } else {
            require(memcmp(b.bytes+xs->sh_offset+x->st_value,h.bytes+ys->sh_offset+y->st_value,x->st_size)==0,name);
        }
    }
    for (uint32_t i=0;i<b.header->e_shnum;++i) {
        const Elf64_Shdr *x=&b.sections[i],*y=&h.sections[i];
        require(strcmp(b.section_names+x->sh_name,h.section_names+y->sh_name)==0 && x->sh_type==y->sh_type,"section identities");
        if (x->sh_type!=SHT_RELA) continue;
        require(x->sh_size==y->sh_size && x->sh_entsize==sizeof(Elf64_Rela) && x->sh_info==y->sh_info && x->sh_info<b.header->e_shnum,"relocation table");
        const Elf64_Rela *a=(const void *)(b.bytes+x->sh_offset),*c=(const void *)(h.bytes+y->sh_offset);
        const char *section=b.section_names+b.sections[x->sh_info].sh_name;
        for (size_t k=0;k<x->sh_size/sizeof(*a);++k) {
            uint64_t expected=a[k].r_offset;
            if (strcmp(section,".data")==0) expected=corresponding_offset(&b,&h,x->sh_info,expected);
            require(same_relocation_target(&b,&h,&a[k],&c[k]) && expected==c[k].r_offset,section);
            ++relocs;
        }
    }
    printf("%u functions, %u objects, %u moved symbols, %u relocations\n",functions,objects,moved,relocs);
    munmap((void *)b.bytes,b.size);
    munmap((void *)h.bytes,h.size);
    return 0;
}
