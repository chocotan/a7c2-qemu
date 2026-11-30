#ifndef MENU_GPE_BIND_H
#define MENU_GPE_BIND_H

#include <elf.h>
#include <stdint.h>

/* No section headers or build-specific native offsets: inspect the loaded ELF. */
static const char *const gpe_bind_names[5] = {
    "_ZN5mpgpe14InitializeDrawENS_3GpeE",
    "_ZN5mpgpe8FillRectENS_3GpeENS_7IntCoreEjjRKNS_13FillRectParamE",
    "_ZN5mpgpe7BitBlitENS_3GpeENS_7IntCoreEjjRKNS_12BitBlitParamE",
    "_ZNK5mpgpe5Gperm4InitEv",
    "_ZN5mpgpe5FlushENS_3GpeENS_7IntCoreEjjRKNS_10FlushParamE"
};
static const char gpe_bind_anchor[] =
    "_ZN5mpgpe13GpermFillRectENS_3GpeENS_7IntCoreEPjRKNS_13FillRectParamE";

struct gpe_bind_image {
    unsigned long base;
    Elf64_Phdr ph[32];
    unsigned int count;
    int mem;
};
struct gpe_bind_page { unsigned long address; int prot, changed; };
struct gpe_bind_slot { unsigned long address, original, replacement; };
extern int getpagesize(void);
/* New cross headers redirect sscanf to GLIBC_2.38; the firmware uses its original ABI. */
extern int gpe_bind_sscanf(const char *, const char *, ...) __asm__("sscanf");

/* Function-address relocations are eager; volatile prevents compiler PLT devirtualization. */
static const volatile struct {
    int (*open)(const char *, int, ...);
    long (*pread)(int, void *, unsigned long, long);
    long (*read)(int, void *, unsigned long);
    int (*close)(int);
    int (*mprotect)(void *, unsigned long, int);
    int (*getpagesize)(void);
    int (*sscanf)(const char *, const char *, ...);
} gpe_bind_io = {open, pread, read, close, mprotect, getpagesize, gpe_bind_sscanf};

static int gpe_bind_read(int fd, unsigned long address, void *out, unsigned long bytes) {
    return address <= 0x7fffffffffffffffUL && bytes <= 0x7fffffffffffffffUL - address &&
        gpe_bind_io.pread(fd, out, bytes, (long)address) == (long)bytes;
}
static int gpe_bind_range(const struct gpe_bind_image *im, unsigned long address,
                          unsigned long bytes, unsigned int flags) {
    if (!bytes || address < im->base) return 0;
    unsigned long offset = address - im->base;
    for (unsigned int i = 0; i < im->count; ++i) {
        const Elf64_Phdr *p = &im->ph[i];
        if (p->p_type == PT_LOAD && (p->p_flags & flags) == flags &&
            offset >= p->p_vaddr && offset - p->p_vaddr <= p->p_memsz &&
            bytes <= p->p_memsz - (offset - p->p_vaddr)) return 1;
    }
    return 0;
}
static unsigned long gpe_bind_pointer(const struct gpe_bind_image *im, unsigned long value,
                                      unsigned long bytes) {
    if (gpe_bind_range(im, value, bytes, PF_R)) return value;
    if (value <= UINT64_MAX - im->base && gpe_bind_range(im, im->base + value, bytes, PF_R))
        return im->base + value;
    return 0;
}
static int gpe_bind_string(const struct gpe_bind_image *im, unsigned long strings,
                           unsigned long size, unsigned long offset, char out[128]) {
    if (offset >= size) return 0;
    unsigned long n = size - offset;
    if (n > 128) n = 128;
    if (!gpe_bind_read(im->mem, strings + offset, out, n)) return 0;
    for (unsigned long i = 0; i < n; ++i) if (!out[i]) return 1;
    return 0;
}
static int gpe_bind_equal(const char *a, const char *b) {
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}
/* Decode only the reviewed ADRP/LDR/ADD/BR x17 PLT sequence. */
static int gpe_bind_plt_cell(unsigned long pc, const uint32_t w[4], unsigned long cell) {
    if ((w[0] & 0x9f00001fu) != 0x90000010u ||
        (w[1] & 0xffc003ffu) != 0xf9400211u ||
        (w[2] & 0xffc003ffu) != 0x91000210u || w[3] != 0xd61f0220u) return 0;
    unsigned long load = ((w[1] >> 10) & 0xfffu) * 8u;
    unsigned long add = (w[2] >> 10) & 0xfffu;
    uint32_t imm = ((w[0] >> 29) & 3u) | (((w[0] >> 5) & 0x7ffffu) << 2);
    int64_t displacement = ((int64_t)(imm & 0xfffffu) - (int64_t)(imm & 0x100000u)) * 4096;
    unsigned long page = pc & ~4095UL;
    if (load != add || (displacement < 0 && page < (unsigned long)-displacement) ||
        (displacement >= 0 && page > UINT64_MAX - (unsigned long)displacement)) return 0;
    page = displacement < 0 ? page - (unsigned long)-displacement : page + (unsigned long)displacement;
    return page <= UINT64_MAX - load && page + load == cell;
}
static int gpe_bind_lazy_plt(const struct gpe_bind_image *im, unsigned long target,
                              unsigned long slot, unsigned long index, unsigned long pltgot) {
    uint32_t resolver[8], entry[4];
    if (!pltgot || (target & 15u) || index > (UINT64_MAX - 32u) / 16u ||
        target > UINT64_MAX - 32u - index * 16u ||
        pltgot > UINT64_MAX - 24u - index * 8u || slot != pltgot + 24u + index * 8u ||
        !gpe_bind_range(im, pltgot, 24, PF_R | PF_W) ||
        !gpe_bind_range(im, target, sizeof resolver, PF_R | PF_X) ||
        !gpe_bind_read(im->mem, target, resolver, sizeof resolver) ||
        resolver[0] != 0xa9bf7bf0u || resolver[5] != 0xd503201fu ||
        resolver[6] != 0xd503201fu || resolver[7] != 0xd503201fu ||
        !gpe_bind_plt_cell(target + 4u, resolver + 1, pltgot + 16u)) return 0;
    unsigned long address = target + 32u + index * 16u;
    return gpe_bind_range(im, address, sizeof entry, PF_R | PF_X) &&
        gpe_bind_read(im->mem, address, entry, sizeof entry) && gpe_bind_plt_cell(address, entry, slot);
}

/* Record actual current permissions, including RELRO, before changing any page. */
static int gpe_bind_page_prot(unsigned long address, unsigned long bytes) {
    int fd = gpe_bind_io.open("/proc/self/maps", 0), result = -1;
    if (fd < 0) return -1;
    char chunk[4096], line[512];
    unsigned int used = 0;
    long n;
    while ((n = gpe_bind_io.read(fd, chunk, sizeof chunk)) > 0 && result < 0) {
        for (long i = 0; i < n; ++i) {
            if (chunk[i] != '\n') {
                if (used + 1 < sizeof line) line[used++] = chunk[i];
                continue;
            }
            line[used] = 0;
            unsigned long start = 0, end = 0;
            char mode[5] = {0};
            if (gpe_bind_io.sscanf(line, "%lx-%lx %4s", &start, &end, mode) == 3 &&
                start <= address && address < end && bytes <= end - address &&
                mode[0] == 'r' && mode[2] != 'x' && mode[3] == 'p') {
                result = 1 | (mode[1] == 'w' ? 2 : 0);
                break;
            }
            used = 0;
        }
    }
    gpe_bind_io.close(fd);
    return result;
}

/* On failure undo only values still owned by this transaction, then its permissions. */
static const char *gpe_bind_write(struct gpe_bind_slot slots[5], struct gpe_bind_page pages[5],
                                 unsigned int count, unsigned long page_size) {
    const char *error = 0;
    unsigned int written = 0;
    for (unsigned int i = 0; i < count; ++i) {
        if (!(pages[i].prot & 2)) {
            if (gpe_bind_io.mprotect((void *)pages[i].address, page_size, pages[i].prot | 2)) {
                error = "GOT page mprotect failed";
                goto undo;
            }
            pages[i].changed = 1;
        }
    }
    for (; written < 5; ++written) {
        unsigned long expected = slots[written].original;
        if (!__atomic_compare_exchange_n((unsigned long *)slots[written].address, &expected,
                slots[written].replacement, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
            error = "GOT value changed during bind";
            goto undo;
        }
    }
    for (unsigned int i = 0; i < 5; ++i) {
        if (__atomic_load_n((unsigned long *)slots[i].address, __ATOMIC_SEQ_CST) != slots[i].replacement) {
            error = "GOT readback mismatch";
            goto undo;
        }
    }
    for (unsigned int i = 0; i < count; ++i) {
        if (pages[i].changed && gpe_bind_io.mprotect((void *)pages[i].address, page_size, pages[i].prot)) {
            error = "GOT permission restore failed";
            goto undo;
        }
        pages[i].changed = 0;
    }
    for (unsigned int i = 0; i < count; ++i) {
        if (gpe_bind_page_prot(pages[i].address, page_size) != pages[i].prot) {
            error = "GOT permission readback mismatch";
            goto undo;
        }
    }
    return 0;
undo:
    for (unsigned int i = 0; i < count; ++i) {
        if (!(pages[i].prot & 2) && !pages[i].changed && written) {
            if (gpe_bind_io.mprotect((void *)pages[i].address, page_size, pages[i].prot | 2)) {
                error = "GOT rollback could not reopen page";
                continue;
            }
            pages[i].changed = 1;
        }
    }
    for (unsigned int i = 0; i < written; ++i) {
        unsigned long page = slots[i].address & ~(page_size - 1);
        int writable = 0;
        for (unsigned int j = 0; j < count; ++j)
            if (pages[j].address == page) writable = (pages[j].prot & 2) || pages[j].changed;
        if (!writable) continue;
        unsigned long expected = slots[i].replacement;
        if (!__atomic_compare_exchange_n((unsigned long *)slots[i].address, &expected,
                slots[i].original, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST) && expected != slots[i].original)
            error = "GOT rollback refused a foreign value";
        if (__atomic_load_n((unsigned long *)slots[i].address, __ATOMIC_SEQ_CST) != slots[i].original)
            error = "GOT rollback readback mismatch";
    }
    for (unsigned int i = 0; i < count; ++i) {
        if (pages[i].changed && gpe_bind_io.mprotect((void *)pages[i].address, page_size, pages[i].prot))
            error = "GOT rollback permission restore failed";
        if (gpe_bind_page_prot(pages[i].address, page_size) != pages[i].prot)
            error = "GOT rollback permission readback mismatch";
    }
    return error;
}

static const char *gpe_bind_workers(unsigned long base, void *anchor,
                                   const unsigned long replacements[5], const char **family) {
    struct gpe_bind_image im;
    im.base = base;
    im.count = 0;
    struct gpe_bind_slot slots[5] = {{0}};
    struct gpe_bind_page pages[5] = {{0}};
    const char *error = "invalid loaded ELF";
    Elf64_Ehdr eh;
    im.mem = gpe_bind_io.open("/proc/self/mem", 0);
    if (family) *family = 0;
    if (im.mem < 0) return "cannot inspect loaded ELF";
#define GPE_BIND_REQUIRE(test, why) do { if (!(test)) { error = why; goto done; } } while (0)
    GPE_BIND_REQUIRE(base && gpe_bind_read(im.mem, base, &eh, sizeof eh) &&
        eh.e_ident[EI_MAG0] == ELFMAG0 && eh.e_ident[EI_MAG1] == ELFMAG1 &&
        eh.e_ident[EI_MAG2] == ELFMAG2 && eh.e_ident[EI_MAG3] == ELFMAG3 &&
        eh.e_ident[EI_CLASS] == ELFCLASS64 && eh.e_ident[EI_DATA] == ELFDATA2LSB &&
        eh.e_ident[EI_VERSION] == EV_CURRENT && eh.e_version == EV_CURRENT &&
        eh.e_type == ET_DYN && eh.e_ehsize == sizeof eh &&
        (eh.e_machine == EM_AARCH64 || eh.e_machine == EM_X86_64) &&
        eh.e_phentsize == sizeof(Elf64_Phdr) && eh.e_phnum && eh.e_phnum <= 32 &&
        eh.e_phoff <= 65536 && base <= UINT64_MAX - eh.e_phoff,
        "unsupported loaded ELF header");
    im.count = eh.e_phnum;
    GPE_BIND_REQUIRE(gpe_bind_read(im.mem, base + eh.e_phoff, im.ph,
                    im.count * sizeof im.ph[0]), "unreadable program headers");
    unsigned long dynamic = 0, dynamic_size = 0;
    for (unsigned int i = 0; i < im.count; ++i) {
        const Elf64_Phdr *p = &im.ph[i];
        GPE_BIND_REQUIRE(p->p_vaddr <= UINT64_MAX - base && p->p_memsz <= UINT64_MAX - base - p->p_vaddr,
                         "overflowing ELF segment");
        if (p->p_type == PT_DYNAMIC) {
            GPE_BIND_REQUIRE(!dynamic, "duplicate PT_DYNAMIC");
            dynamic = base + p->p_vaddr;
            dynamic_size = p->p_memsz;
        }
    }
    GPE_BIND_REQUIRE(gpe_bind_range(&im, base, sizeof eh, PF_R) &&
        gpe_bind_range(&im, base + eh.e_phoff, im.count * sizeof im.ph[0], PF_R) &&
        dynamic_size && dynamic_size <= 65536 && dynamic_size % sizeof(Elf64_Dyn) == 0 &&
        gpe_bind_range(&im, dynamic, dynamic_size, PF_R), "invalid dynamic segment bounds");
    unsigned long strtab = 0, strsz = 0, symtab = 0, syment = 0, jmprel = 0,
        relsz = 0, reltype = 0, soname = UINT64_MAX, pltgot = 0;
    int ended = 0, bind_now = 0;
    for (unsigned long off = 0; off < dynamic_size; off += sizeof(Elf64_Dyn)) {
        Elf64_Dyn d;
        GPE_BIND_REQUIRE(gpe_bind_read(im.mem, dynamic + off, &d, sizeof d), "unreadable dynamic entry");
        if (d.d_tag == DT_NULL) { ended = 1; break; }
#define GPE_BIND_TAG(tag, field) case tag: GPE_BIND_REQUIRE(!(field), "duplicate dynamic tag"); field = d.d_un.d_val; break
        switch (d.d_tag) {
        GPE_BIND_TAG(DT_STRTAB, strtab);
        GPE_BIND_TAG(DT_STRSZ, strsz);
        GPE_BIND_TAG(DT_SYMTAB, symtab);
        GPE_BIND_TAG(DT_SYMENT, syment);
        GPE_BIND_TAG(DT_JMPREL, jmprel);
        GPE_BIND_TAG(DT_PLTRELSZ, relsz);
        GPE_BIND_TAG(DT_PLTREL, reltype);
        GPE_BIND_TAG(DT_PLTGOT, pltgot);
        case DT_BIND_NOW: bind_now = 1; break;
        case DT_FLAGS: if (d.d_un.d_val & DF_BIND_NOW) bind_now = 1; break;
        case DT_FLAGS_1: if (d.d_un.d_val & DF_1_NOW) bind_now = 1; break;
        case DT_SONAME: GPE_BIND_REQUIRE(soname == UINT64_MAX, "duplicate SONAME"); soname = d.d_un.d_val; break;
        default: break;
        }
#undef GPE_BIND_TAG
    }
    GPE_BIND_REQUIRE(ended && strsz && strsz <= 0x100000 && syment == sizeof(Elf64_Sym) &&
        reltype == DT_RELA && relsz && relsz <= 0x100000 && relsz % sizeof(Elf64_Rela) == 0,
        "missing or unsupported ELF binding tables");
    strtab = gpe_bind_pointer(&im, strtab, strsz);
    symtab = gpe_bind_pointer(&im, symtab, sizeof(Elf64_Sym));
    jmprel = gpe_bind_pointer(&im, jmprel, relsz);
    if (pltgot) pltgot = gpe_bind_pointer(&im, pltgot, 24);
    char name[128];
    GPE_BIND_REQUIRE(strtab && symtab && jmprel &&
        gpe_bind_string(&im, strtab, strsz, soname, name), "ELF table outside readable segments");
    int stock = gpe_bind_equal(name, "libgpe.so");
    GPE_BIND_REQUIRE(stock || gpe_bind_equal(name, "libgpe_pfw.so"), "unknown GPE SONAME");
    GPE_BIND_REQUIRE(!stock || eh.e_machine == EM_AARCH64, "stock calibration requires AArch64");
    static const unsigned long stock_slots[5] = {0x29670, 0x29680, 0x29160, 0x29540, 0x29110};
    static const unsigned long stock_symbols[5] = {0xbf78, 0xc0d4, 0xce28, 0xa3d4, 0xc514};
    unsigned int found = 0;
    for (unsigned long off = 0; off < relsz; off += sizeof(Elf64_Rela)) {
        Elf64_Rela r;
        Elf64_Sym s;
        GPE_BIND_REQUIRE(gpe_bind_read(im.mem, jmprel + off, &r, sizeof r), "unreadable PLT relocation");
        unsigned long index = ELF64_R_SYM(r.r_info);
        GPE_BIND_REQUIRE(index < 0x100000 && index <= (UINT64_MAX - symtab) / sizeof s &&
            gpe_bind_range(&im, symtab + index * sizeof s, sizeof s, PF_R) &&
            gpe_bind_read(im.mem, symtab + index * sizeof s, &s, sizeof s) &&
            gpe_bind_string(&im, strtab, strsz, s.st_name, name), "invalid PLT symbol bounds");
        for (unsigned int i = 0; i < 5; ++i) {
            if (!gpe_bind_equal(name, gpe_bind_names[i])) continue;
            GPE_BIND_REQUIRE(!slots[i].address && r.r_addend == 0 &&
                ELF64_R_TYPE(r.r_info) == (eh.e_machine == EM_AARCH64 ? R_AARCH64_JUMP_SLOT : R_X86_64_JUMP_SLOT),
                "duplicate or non-JUMP_SLOT worker relocation");
            GPE_BIND_REQUIRE(ELF64_ST_TYPE(s.st_info) == STT_FUNC && ELF64_ST_BIND(s.st_info) == STB_GLOBAL &&
                ELF64_ST_VISIBILITY(s.st_other) == STV_DEFAULT && s.st_shndx != SHN_UNDEF && s.st_shndx < SHN_LORESERVE &&
                s.st_value <= UINT64_MAX - base && gpe_bind_range(&im, base + s.st_value, s.st_size, PF_R | PF_X),
                "worker is not a defined interposable function");
            GPE_BIND_REQUIRE(!stock || (r.r_offset == stock_slots[i] && s.st_value == stock_symbols[i] &&
                (unsigned long)anchor == base + 0xa758), "stock GPE calibration mismatch");
            GPE_BIND_REQUIRE(r.r_offset <= UINT64_MAX - base && !(r.r_offset & 7) &&
                gpe_bind_range(&im, base + r.r_offset, 8, PF_R | PF_W) &&
                !gpe_bind_range(&im, base + r.r_offset, 8, PF_X), "worker GOT slot outside data segment");
            slots[i].address = base + r.r_offset;
            slots[i].replacement = replacements[i];
            GPE_BIND_REQUIRE(replacements[i] && gpe_bind_read(im.mem, slots[i].address, &slots[i].original, 8) &&
                (slots[i].original == replacements[i] || slots[i].original == base + s.st_value ||
                 (!bind_now && eh.e_machine == EM_AARCH64 &&
                  gpe_bind_lazy_plt(&im, slots[i].original, slots[i].address, off / sizeof r, pltgot))),
                "unexpected worker GOT target");
            for (unsigned int j = 0; j < 5; ++j)
                GPE_BIND_REQUIRE(j == i || slots[j].address != slots[i].address, "aliased worker GOT slots");
            ++found;
        }
    }
    GPE_BIND_REQUIRE(found == 5, "five public worker JUMP_SLOTs required");
    unsigned int references[5] = {0};
    for (unsigned long off = 0; off < relsz; off += sizeof(Elf64_Rela)) {
        Elf64_Rela r;
        GPE_BIND_REQUIRE(gpe_bind_read(im.mem, jmprel + off, &r, sizeof r), "unreadable PLT relocation");
        for (unsigned int i = 0; i < 5; ++i)
            if (r.r_offset == slots[i].address - base) ++references[i];
    }
    for (unsigned int i = 0; i < 5; ++i)
        GPE_BIND_REQUIRE(references[i] == 1, "foreign relocation aliases a worker GOT slot");
    /* The caller's anchor must be this image's own exported client entry. */
    GPE_BIND_REQUIRE(gpe_bind_range(&im, (unsigned long)anchor, 1, PF_R | PF_X), "foreign GPE anchor");
    long page_size = gpe_bind_io.getpagesize();
    GPE_BIND_REQUIRE(page_size > 0 && !(page_size & (page_size - 1)), "invalid host page size");
    unsigned int page_count = 0;
    for (unsigned int i = 0; i < 5; ++i) {
        unsigned long address = slots[i].address & ~((unsigned long)page_size - 1);
        unsigned int j = 0;
        for (; j < page_count; ++j) if (pages[j].address == address) break;
        if (j != page_count) continue;
        int prot = gpe_bind_page_prot(address, (unsigned long)page_size);
        GPE_BIND_REQUIRE(prot >= 0, "unknown or executable GOT page permissions");
        pages[page_count++] = (struct gpe_bind_page){address, prot, 0};
    }
    error = gpe_bind_write(slots, pages, page_count, (unsigned long)page_size);
    if (!error && family) *family = stock ? "stock-calibrated" : "native-elf";
done:
    gpe_bind_io.close(im.mem);
#undef GPE_BIND_REQUIRE
    return error;
}
#endif
