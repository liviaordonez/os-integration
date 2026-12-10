CFLAGS = -Wall -fcommon -fno-builtin -I include -I .
KERNEL = src/*.c util/*.c sys/disk/disk.c sys/mem/mem.c

empty-iso:
	dd if=/dev/zero bs=4096 count=161 > sys/empty-fs.iso

fs-maker:
	mkdir -p bin
	gcc $(CFLAGS) fs-maker.c sys/disk/disk.c -o bin/fs-maker

# Run on a freshly formatted disk: make empty-iso fs-maker && ./bin/fs-maker
.PHONY: test shell-image
test:
	mkdir -p bin
	gcc $(CFLAGS) test/test1_host_to_fs.c $(KERNEL) -o bin/test1
	gcc $(CFLAGS) test/test2_fs_to_host.c $(KERNEL) -o bin/test2
	gcc $(CFLAGS) test/test3_persist.c $(KERNEL) -o bin/test3
	gcc $(CFLAGS) test/test4_paths.c $(KERNEL) -o bin/test4

# Build a fixed-address shell and persist its executable bytes as /shell.
shell-image:
	mkdir -p bin ../shell-stencil/bin
	$(MAKE) empty-iso
	$(MAKE) fs-maker
	./bin/fs-maker
	gcc -Wno-builtin-declaration-mismatch -Os -fno-builtin -fno-pie -no-pie -fno-stack-protector -z execstack -nostdlib -static -Wl,-e,main -Wl,--build-id=none -I../shell-stencil/include -I../shell-stencil -I../shell-stencil/util ../shell-stencil/util/string.c ../shell-stencil/src/exec.c ../shell-stencil/src/input.c ../shell-stencil/src/runtime.c ../shell-stencil/test/shell.c -o ../shell-stencil/bin/shell
	$(CC) $(CFLAGS) test/shell_image.c $(KERNEL) -o bin/shell-image
	./bin/shell-image ../shell-stencil/bin/shell

clean:
	rm -f bin/*
