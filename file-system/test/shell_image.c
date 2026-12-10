#include "slab_allocator.h"
#include "svfs.h"

#include <assert.h>
#include <stdio.h>
extern void *malloc(unsigned long size);
extern void free(void *ptr);

int main(int argc, char **argv) {
    assert(argc == 2);
    // read input binary from host file into memory
    FILE *host = fopen(argv[1], "rb");
    assert(host != NULL);
    assert(fseek(host, 0, SEEK_END) == 0);
    long size = ftell(host);
    assert(size > 0);
    rewind(host);
    char *bytes = malloc((size_t)size);
    assert(bytes != NULL);
    assert(fread(bytes, 1, (size_t)size, host) == (size_t)size);
    fclose(host);

    // init subsystems and write binary to /shell in svfs
    assert(mem_init() == 0);
    slab_init();
    svfs_init();
    vnode_t *root = vfs_root_fs.fs_root;
    vnode_t *shell;
    assert(root->vn_ops->mknod(root, "shell", 5, &shell) == 0);
    assert(shell->vn_ops->write(shell, 0, bytes, size) == size);
    mobj_flush(&shell->vn_mobj);

    // read back from /shell and verify contents match
    char *stored = malloc((size_t)size);
    assert(stored != NULL);
    assert(shell->vn_ops->read(shell, 0, stored, size) == size);
    for (long i = 0; i < size; ++i) assert(stored[i] == bytes[i]);
    printf("shell-image: stored and verified %ld bytes at /shell\n", size);
    free(stored);
    free(bytes);
    return 0;
}
