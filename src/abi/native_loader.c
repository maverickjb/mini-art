#include "abi.h"

#include <dlfcn.h>
#include <elf.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

struct NativeLib {
    void *handle;
    uint8_t *base;
    size_t span;
    const Elf64_Sym *syms;
    uint32_t sym_count;
    const char *strtab;
};

static void *symbol_address(const NativeLib *lib, const Elf64_Sym *sym)
{
    if (sym->st_shndx == SHN_UNDEF || sym->st_value == 0) {
        return NULL;
    }
    return lib->base + sym->st_value;
}

static const Elf64_Sym *find_symbol(const NativeLib *lib, const char *name)
{
    uint32_t i;

    for (i = 0; i < lib->sym_count; i++) {
        if (strcmp(lib->strtab + lib->syms[i].st_name, name) == 0) {
            return &lib->syms[i];
        }
    }
    return NULL;
}

NativeLib *native_loader_load(const char *path)
{
    NativeLib *lib;
    void *handle;

    if (path == NULL) {
        return NULL;
    }

    handle = dlopen(path, RTLD_NOW);
    if (handle == NULL) {
        return NULL;
    }

    lib = calloc(1, sizeof(*lib));
    if (lib == NULL) {
        dlclose(handle);
        return NULL;
    }
    lib->handle = handle;
    return lib;
}

void native_loader_close(NativeLib *lib)
{
    if (lib == NULL) {
        return;
    }
    if (lib->handle != NULL) {
        dlclose(lib->handle);
    }
    if (lib->base != NULL && lib->span != 0) {
        munmap(lib->base, lib->span);
    }
    free(lib);
}

static int prot_of(uint32_t flags)
{
    int prot = 0;

    if ((flags & PF_R) != 0) {
        prot |= PROT_READ;
    }
    if ((flags & PF_W) != 0) {
        prot |= PROT_WRITE;
    }
    if ((flags & PF_X) != 0) {
        prot |= PROT_EXEC;
    }
    return prot;
}

static void missing_symbol(void)
{
    fprintf(stderr, "unresolved bionic symbol\n");
    abort();
}

static int bind_jump_slots(NativeLib *lib, const uint8_t *dyn_base, uint64_t jmprel, uint64_t pltrelsz)
{
    const Elf64_Rela *rela;
    uint64_t i;
    uint64_t count;

    if (jmprel == 0 || pltrelsz == 0) {
        return 0;
    }
    rela = (const Elf64_Rela *)(dyn_base + jmprel);
    count = pltrelsz / sizeof(*rela);
    for (i = 0; i < count; i++) {
        const Elf64_Sym *sym = &lib->syms[ELF64_R_SYM(rela[i].r_info)];
        const char *name = lib->strtab + sym->st_name;
        void (*fallback)(void) = missing_symbol;
        void *fn = dlsym(RTLD_DEFAULT, name);
        void **slot = (void **)(lib->base + rela[i].r_offset);

        if (fn == NULL) {
            memcpy(&fn, &fallback, sizeof(fn));
        }
        *slot = fn;
    }
    return 0;
}

NativeLib *native_loader_map(const void *bytes, size_t size)
{
    const uint8_t *file = bytes;
    const Elf64_Ehdr *ehdr;
    const Elf64_Phdr *phdrs;
    const Elf64_Dyn *dyn;
    NativeLib *lib;
    uint8_t *base;
    uint16_t i;
    long page;
    uint64_t span_end = 0;
    uint64_t rela = 0;
    uint64_t relasz = 0;
    uint64_t jmprel = 0;
    uint64_t pltrelsz = 0;
    uint64_t symtab = 0;
    uint64_t strtab = 0;
    uint64_t hash = 0;

    if (file == NULL || size < sizeof(*ehdr)) {
        return NULL;
    }
    ehdr = (const Elf64_Ehdr *)file;
    if (memcmp(ehdr->e_ident, ELFMAG, SELFMAG) != 0 || ehdr->e_machine != EM_X86_64 ||
        ehdr->e_phoff + (uint64_t)ehdr->e_phnum * ehdr->e_phentsize > size) {
        return NULL;
    }
    phdrs = (const Elf64_Phdr *)(file + ehdr->e_phoff);
    page = sysconf(_SC_PAGESIZE);
    for (i = 0; i < ehdr->e_phnum; i++) {
        uint64_t end;
        if (phdrs[i].p_type != PT_LOAD) {
            continue;
        }
        end = phdrs[i].p_vaddr + phdrs[i].p_memsz;
        if (end > span_end) {
            span_end = end;
        }
    }
    if (span_end == 0 || page <= 0) {
        return NULL;
    }
    span_end = (span_end + (uint64_t)page - 1) & ~((uint64_t)page - 1);
    base = mmap(NULL, span_end, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (base == MAP_FAILED) {
        return NULL;
    }
    for (i = 0; i < ehdr->e_phnum; i++) {
        if (phdrs[i].p_type != PT_LOAD || phdrs[i].p_filesz == 0) {
            continue;
        }
        if (phdrs[i].p_offset + phdrs[i].p_filesz > size) {
            munmap(base, span_end);
            return NULL;
        }
        memcpy(base + phdrs[i].p_vaddr, file + phdrs[i].p_offset, phdrs[i].p_filesz);
    }
    dyn = NULL;
    for (i = 0; i < ehdr->e_phnum; i++) {
        if (phdrs[i].p_type == PT_DYNAMIC) {
            dyn = (const Elf64_Dyn *)(base + phdrs[i].p_vaddr);
            break;
        }
    }
    if (dyn == NULL) {
        munmap(base, span_end);
        return NULL;
    }
    for (; dyn->d_tag != DT_NULL; dyn++) {
        if (dyn->d_tag == DT_RELA) {
            rela = dyn->d_un.d_ptr;
        } else if (dyn->d_tag == DT_RELASZ) {
            relasz = dyn->d_un.d_val;
        } else if (dyn->d_tag == DT_JMPREL) {
            jmprel = dyn->d_un.d_ptr;
        } else if (dyn->d_tag == DT_PLTRELSZ) {
            pltrelsz = dyn->d_un.d_val;
        } else if (dyn->d_tag == DT_SYMTAB) {
            symtab = dyn->d_un.d_ptr;
        } else if (dyn->d_tag == DT_STRTAB) {
            strtab = dyn->d_un.d_ptr;
        } else if (dyn->d_tag == DT_HASH) {
            hash = dyn->d_un.d_ptr;
        }
    }
    if (rela == 0 || symtab == 0 || strtab == 0 || hash == 0) {
        munmap(base, span_end);
        return NULL;
    }
    {
        const Elf64_Rela *entries = (const Elf64_Rela *)(base + rela);
        uint64_t count = relasz / sizeof(*entries);
        uint64_t n;
        for (n = 0; n < count; n++) {
            if (ELF64_R_TYPE(entries[n].r_info) == R_X86_64_RELATIVE) {
                uint64_t *slot = (uint64_t *)(base + entries[n].r_offset);
                *slot = (uint64_t)base + (uint64_t)entries[n].r_addend;
            }
        }
    }
    lib = calloc(1, sizeof(*lib));
    if (lib == NULL) {
        munmap(base, span_end);
        return NULL;
    }
    lib->base = base;
    lib->span = span_end;
    lib->syms = (const Elf64_Sym *)(base + symtab);
    lib->strtab = (const char *)(base + strtab);
    lib->sym_count = ((const uint32_t *)(base + hash))[1];
    if (bind_jump_slots(lib, base, jmprel, pltrelsz) != 0) {
        native_loader_close(lib);
        return NULL;
    }
    for (i = 0; i < ehdr->e_phnum; i++) {
        uintptr_t start;
        uintptr_t end;
        if (phdrs[i].p_type != PT_LOAD) {
            continue;
        }
        start = ((uintptr_t)base + phdrs[i].p_vaddr) & ~((uintptr_t)page - 1);
        end = ((uintptr_t)base + phdrs[i].p_vaddr + phdrs[i].p_memsz + (uintptr_t)page - 1) &
              ~((uintptr_t)page - 1);
        if (mprotect((void *)start, end - start, prot_of(phdrs[i].p_flags)) != 0) {
            native_loader_close(lib);
            return NULL;
        }
    }
    return lib;
}

void *native_loader_symbol(NativeLib *lib, const char *name)
{
    const Elf64_Sym *sym;

    if (lib == NULL || name == NULL) {
        return NULL;
    }
    if (lib->handle != NULL) {
        return dlsym(lib->handle, name);
    }
    sym = find_symbol(lib, name);
    if (sym == NULL) {
        return NULL;
    }
    return symbol_address(lib, sym);
}
