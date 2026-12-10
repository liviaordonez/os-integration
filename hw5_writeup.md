## HW5 Integration Log

### December 1, 2026: reviewing stencils and establishing component tests

- read `assignment.md` to understand the baseline requirements: buddy allocation in proc and file-system, shell storage on the file-system image, and init starting the shell.
- looked through past work to refresh on how each part was implemented. Ran my existing tests to make sure they all still pass (they do). 
- specifically ran `make mm_test` and the proc `boot_test`, `fork_test`, and `kill_test`; for the file system, ran `test1`, `test2`, `test3 write`, `test3 read`, and `test4`.

### December 4, 2026: store the shell on the file-system image

- added `make shell-image` in `file-system` Makefile. It creates a fresh image, builds the shell with `-fno-pie -no-pie -fno-stack-protector -z execstack`, creates `/shell` in the root directory, writes and flushes the executable bytes, then reads and compares them.
- the first version stored and verified a dynamically linked shell. A first boot harness read and checked the ELF but called a separately linked shell entry. Storage, parsing, verification, and control flow all seemed to be working, but the requirement is to run the verified image from storage. So, I need to continue the integration.
- fixed some of the shell-stencil errors that were exposed by boot testing. the `exit` comparison used the wrong expected value, command input was added to uninitialized storage, EOF did not exit the loop cleanly, and parsed input was not reset between commands. These should all be fixed now.

### December 5, 2026: integrating buddy allocation and proc boot

- i copied the buddy allocator into proc and file-system stencils. Their existing `slab_init()` entry point now initializes buddy memory. Buddy metadata uses the bootstrap bump allocator, subsequent object allocations use `buddy_obj_alloc/free`, and page allocations use `page_alloc_n/free_n`.
- added `mem_size` to proc and file-system memory devices and initialized it from the allocated memory size for the buddy pool bounds.
- the process boot order is `mem_init`, `slab_init`, `proc_init`, `kthread_init`, `sched_init`, and `proc_idleproc_init`. in the integrated boot test, `disk_init` and `svfs_init` run after memory setup and before proc/init creation
- initial shell boot attempt crashed during file-system calls. Tracing it to `context_setup` showed that the program started with a misaligned stack pointer, breaking x86-64 function entry rules. corrected the stack setup.. shell/libc calls then ran.
- fixed proc Makefile compile rules that were passing object files to GCC with `-c`, which caused those object inputs to be ignored.

### December 9, 2026: executing `main` from the stored shell image

- the regular shell was dynamically linked, so running it directly would require a dynamic loader and thread-local storage setup
- rebuilt the shell! now it is a standalone, fixed-address executable with direct system-call wrappers for I/O and memory. also added a loader to map its segments into memory, locate main, and launch it. (`proc-stencil/src/elf_shell.c`)
- the shell build in file-system Makefile has the fixed-address and executable-stack settings and adds `-nostdlib -static -Wl,-e,main`. the resulting executable fits the existing disk image.
- added `proc-stencil/test/shell_boot_test.c` as the full integration test. `make shellboot` rebuilds the shell image and test, initializes memory/FS/proc, starts init, reads `/shell` into buddy memory, maps and invokes the stored image's `main`, and feeds it `exit`. It passed with the shell returning status 0.
- added `make shellrun` to use the same boot path with terminal input. Tested it with `/bin/echo hi` followed by `exit`: the command printed `hi` and the shell exited.

### final verifications

- `mm-stencil`: `make mm_test` passed all buddy allocator scenarios.
- `proc-stencil`: built and ran `boot_test`, `fork_test`, `kill_test`, and `test/shell_boot_test.c` through `make shellboot`. all passed with buddy allocation enabled.
- `file-system`: rebuilt and ran `test1`, `test2`, `test3 write`, `test3 read`, and `test4`. copy-in, copy-out, persistence, and path tests passed.
- `shell-stencil`: string test passed. sending `exit` into its shell returned status 0.


### how to run
- cd into `proc-stencil`
- then run: 
    - `make shellrun`

### new files added - overview

- `proc-stencil/include/buddy_allocator.h` and `proc-stencil/src/buddy_allocator.c`: buddy allocator interface and implementation used by proc.
- `file-system/include/buddy_allocator.h` and `file-system/src/buddy_allocator.c`: buddy allocator interface and implementation used by file-system.
- `proc-stencil/include/elf_shell.h` and `proc-stencil/src/elf_shell.c`: shell ELF loading, `main` lookup, and test input setup.
- `proc-stencil/test/shell_boot_test.c`: end-to-end boot test. `make shellboot` runs it with scripted input and `make shellrun` runs it interactively.
- `file-system/test/shell_image.c`: stores the built shell at `/shell` and verifies the bytes.
- `shell-stencil/src/runtime.c`: shell runtime for input/output, allocation, and host process syscalls.
