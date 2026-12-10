CC = gcc
FLAGS = -Og -g -Wall -fno-builtin
LIBFLAGS = -c
INCLUDE = -I. -Iinclude

# DEVS = mem disk cpu
DEVS = mem
UTILS = spinlock list string
ALLOCS = slaballocator buddyallocator
LIBS = proc kthread context sched
ALL = $(DEVS) $(UTILS) $(ALLOCS) $(LIBS)

# DEVOBJS = bin/mem.o bin/disk.o bin/cpu.o
DEVOBJS = bin/mem.o
UTILOBJS = bin/spinlock.o bin/list.o bin/string.o
ALLOCOBJS = bin/slab_allocator.o bin/buddy_allocator.o
LIBOBJS = bin/proc.o bin/kthread.o bin/context.o bin/sched.o
ALLOBJS = $(DEVOBJS) $(UTILOBJS) $(ALLOCOBJS) $(LIBOBJS)

mem:
	mkdir -p bin
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) sys/mem/mem.c -o bin/mem.o

spinlock:
	mkdir -p bin
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) util/spinlock.c -o bin/spinlock.o

list:
	mkdir -p bin
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) util/list.c -o bin/list.o

string:
	mkdir -p bin
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) util/string.c -o bin/string.o

slaballocator:
	mkdir -p bin
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) src/slab_allocator.c -o bin/slab_allocator.o

buddyallocator:
	mkdir -p bin
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) src/buddy_allocator.c -o bin/buddy_allocator.o

proc: $(UTILS) $(ALLOCS)
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) src/proc.c -o bin/proc.o

kthread: $(UTILS) $(ALLOCS)
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) src/kthread.c -o bin/kthread.o

context: $(UTILS) $(ALLOCS)
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) src/context.c -o bin/context.o

sched: $(UTILS) $(ALLOCS)
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) src/sched.c -o bin/sched.o

boottest: $(ALL)
	$(CC) $(FLAGS) $(INCLUDE) $(ALLOBJS) test/boot_test.c -o bin/boot_test

forktest: $(ALL)
	$(CC) $(FLAGS) $(INCLUDE) $(ALLOBJS) test/fork_test.c -o bin/fork_test

killtest: $(ALL)
	$(CC) $(FLAGS) $(INCLUDE) $(ALLOBJS) test/kill_test.c -o bin/kill_test

.PHONY: shellboot shellrun

bin/shell_boot_test: $(ALL)
	$(MAKE) -C ../file-system shell-image
	$(CC) -Og -g -Wall -fcommon -fno-builtin -no-pie -Wl,-Ttext-segment=0x10000000 -I../file-system -I../file-system/include -I. -Iinclude test/shell_boot_test.c src/elf_shell.c sys/mem/mem.c util/spinlock.c util/list.c ../file-system/util/string.c src/slab_allocator.c src/buddy_allocator.c src/proc.c src/kthread.c src/context.c src/sched.c ../file-system/src/mobj.c ../file-system/src/namev.c ../file-system/src/svfs.c ../file-system/src/vnode.c ../file-system/sys/disk/disk.c -o bin/shell_boot_test

shellboot: bin/shell_boot_test
	cd ../file-system && ../proc-stencil/bin/shell_boot_test

shellrun: bin/shell_boot_test
	cd ../file-system && ../proc-stencil/bin/shell_boot_test --interactive

clean:
	rm -f bin/*
