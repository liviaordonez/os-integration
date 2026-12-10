#include "kthread.h"
#include "elf_shell.h"
#include "proc.h"
#include "sched.h"
#include "slab_allocator.h"
#include "svfs.h"
#include "sys/disk/disk.h"

#include <stddef.h>

static shell_entry_t proc_shell_start;
static context_t bootstrap_ctx;
static int shell_loaded;
static int shell_status = -1;

static void *initproc_run(long arg1, void *arg2) {
    (void)arg1;
    (void)arg2;
    vnode_t *shell;
    vnode_t *root = vfs_root_fs.fs_root;
    if (!root || root->vn_ops->lookup(root, "shell", 5, &shell) != 0)
        return (void *)1;

    long size = shell->vn_len;
    int pages = (int)((size + PAGE_SIZE - 1) / PAGE_SIZE);
    void *image = page_alloc_n(pages);
    if (!image || shell->vn_ops->read(shell, 0, image, size) != size) {
        if (image) page_free_n(image, pages);
        return (void *)1;
    }
    shell_loaded = shell_load_elf(image, (size_t)size, &proc_shell_start) == 0;
    page_free_n(image, pages);
    if (!shell_loaded) return (void *)1;

    char *argv[] = {"shell", NULL};
    shell_status = proc_shell_start(1, argv);
    return (void *)(long)shell_status;
}

static void *start_initproc(long arg1, void *arg2) {
    (void)arg1;
    (void)arg2;
    proc_initproc = proc_create("init");
    kthread_t *thread = kthread_create(proc_initproc, initproc_run, 0, NULL);
    if (!proc_initproc || !thread) return NULL;
    curproc = proc_initproc;
    curthr = thread;
    context_make_active(&thread->kt_ctx);
    return NULL;
}

int main(int argc, char **argv) {
    int interactive = argc == 2 && argv[1][0] == '-' &&
                      argv[1][1] == '-' && argv[1][2] == 'i';
    if (!interactive && shell_prepare_stdin() != 0) return 1;

    if (mem_init() != 0) return 1;
    slab_init();
    if (disk_init() != 0) return 1;
    svfs_init();
    proc_init();
    kthread_init();
    sched_init();
    proc_idleproc_init();

    void *stack = page_alloc_n(1);
    if (!stack) return 1;
    context_setup(&bootstrap_ctx, start_initproc, 0, NULL, stack, PAGE_SIZE,
                  NULL);
    context_switch(&bios_ctx, &bootstrap_ctx);

    return shell_loaded && shell_status == 0 ? 0 : 1;
}
