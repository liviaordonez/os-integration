#ifndef ELF_SHELL_H
#define ELF_SHELL_H

#include <stddef.h>

typedef int (*shell_entry_t)(int argc, char **argv);

int shell_prepare_stdin(void);
int shell_load_elf(const void *image, size_t image_size,
                   shell_entry_t *entry);

#endif
