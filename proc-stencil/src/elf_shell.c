#include "elf_shell.h"

#include <elf.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define LOAD_PAGE 4096UL

// make sure offset + length fits inside total without overflowing
static int range_ok(size_t total, uint64_t offset, uint64_t length) {
    return offset <= total && length <= total - (size_t)offset;
}

int shell_prepare_stdin(void) {
    FILE *input = tmpfile();
    if (!input) return -1;

    // write "exit" to a temp file and hook it up as stdin so the shell exits cleanly
    if (fputs("exit\n", input) < 0 || fflush(input) != 0 ||
        fseek(input, 0, SEEK_SET) != 0 || dup2(fileno(input), STDIN_FILENO) < 0) {
        fclose(input);
        return -1;
    }
    fclose(input);
    return 0;
}

int shell_load_elf(const void *image, size_t image_size,
                   shell_entry_t *entry) {
    const unsigned char *bytes = image;
    if (!image || !entry || image_size < sizeof(Elf64_Ehdr)) return -1;

    // verify this is a valid 64-bit x86-64 static executable
    const Elf64_Ehdr *eh = (const Elf64_Ehdr *)bytes;
    if (memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0 ||
        eh->e_ident[EI_CLASS] != ELFCLASS64 ||
        eh->e_ident[EI_DATA] != ELFDATA2LSB || eh->e_type != ET_EXEC ||
        eh->e_machine != EM_X86_64 || eh->e_phentsize != sizeof(Elf64_Phdr) ||
        !range_ok(image_size, eh->e_phoff,
                  (uint64_t)eh->e_phnum * sizeof(Elf64_Phdr)) ||
        eh->e_shentsize != sizeof(Elf64_Shdr) ||
        !range_ok(image_size, eh->e_shoff,
                  (uint64_t)eh->e_shnum * sizeof(Elf64_Shdr)))
        return -1;

    // loop through program headers and map loadable segments into memory
    const Elf64_Phdr *ph = (const Elf64_Phdr *)(bytes + eh->e_phoff);
    for (int i = 0; i < eh->e_phnum; ++i) {
        if (ph[i].p_type != PT_LOAD) continue;
        if (!range_ok(image_size, ph[i].p_offset, ph[i].p_filesz) ||
            ph[i].p_filesz > ph[i].p_memsz)
            return -1;

        // page-align the start address and total mapping size
        uintptr_t start = (uintptr_t)ph[i].p_vaddr & ~(LOAD_PAGE - 1);
        uintptr_t delta = (uintptr_t)ph[i].p_vaddr - start;
        uintptr_t length = (delta + ph[i].p_memsz + LOAD_PAGE - 1) &
                           ~(LOAD_PAGE - 1);
        if (length == 0) continue;

        // allocate memory at the virtual address the binary expects
        void *mapped = mmap((void *)start, length,
                            PROT_READ | PROT_WRITE | PROT_EXEC,
                            MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
        if (mapped == MAP_FAILED || mapped != (void *)start) return -1;

        // copy segment data from file and zero out remaining bss space
        memcpy((void *)ph[i].p_vaddr, bytes + ph[i].p_offset,
               ph[i].p_filesz);
        memset((void *)(ph[i].p_vaddr + ph[i].p_filesz), 0,
               ph[i].p_memsz - ph[i].p_filesz);
    }

    // search the symbol table to find the memory address of main()
    if (eh->e_shstrndx >= eh->e_shnum) return -1;
    const Elf64_Shdr *sh = (const Elf64_Shdr *)(bytes + eh->e_shoff);
    for (int i = 0; i < eh->e_shnum; ++i) {
        if (sh[i].sh_type != SHT_SYMTAB || sh[i].sh_entsize != sizeof(Elf64_Sym) ||
            sh[i].sh_link >= eh->e_shnum ||
            !range_ok(image_size, sh[i].sh_offset, sh[i].sh_size))
            continue;

        // grab the matching string table so we can read symbol names
        const Elf64_Shdr *strtab = &sh[sh[i].sh_link];
        if (!range_ok(image_size, strtab->sh_offset, strtab->sh_size))
            continue;
        const char *strings = (const char *)(bytes + strtab->sh_offset);
        const Elf64_Sym *sym = (const Elf64_Sym *)(bytes + sh[i].sh_offset);
        size_t nsyms = sh[i].sh_size / sizeof(*sym);

        // look for the "main" function and save its address as the entry point
        for (size_t j = 0; j < nsyms; ++j) {
            if (sym[j].st_name < strtab->sh_size &&
                strcmp(strings + sym[j].st_name, "main") == 0 &&
                ELF64_ST_TYPE(sym[j].st_info) == STT_FUNC &&
                sym[j].st_value != 0) {
                *entry = (shell_entry_t)(uintptr_t)sym[j].st_value;
                return 0;
            }
        }
    }
    return -1;
}
