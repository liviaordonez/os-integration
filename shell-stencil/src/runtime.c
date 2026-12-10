#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>

// dummy file handles mapped to fds
FILE *stdin = (FILE *)1;
FILE *stdout = (FILE *)1;
FILE *stderr = (FILE *)2;

static unsigned char heap[16 * 1024 * 1024];
static size_t heap_used;
typedef union alloc_header {
    size_t size;
    void *alignment;
} alloc_header_t;

// raw x86_64 linux syscall wrappers
static long syscall3(long number, long a, long b, long c) {
    register long result __asm__("rax") = number;
    __asm__ volatile("syscall" : "+a"(result)
                     : "D"(a), "S"(b), "d"(c)
                     : "rcx", "r11", "memory");
    return result;
}

static long syscall4(long number, long a, long b, long c, long d) {
    register long result __asm__("rax") = number;
    register long fourth __asm__("r10") = d;
    __asm__ volatile("syscall" : "+a"(result)
                     : "D"(a), "S"(b), "d"(c), "r"(fourth)
                     : "rcx", "r11", "memory");
    return result;
}

ssize_t read(int fd, void *buf, size_t count) {
    return (ssize_t)syscall3(0, fd, (long)buf, count);
}

ssize_t write(int fd, const void *buf, size_t count) {
    return (ssize_t)syscall3(1, fd, (long)buf, count);
}

// reads a line from stdin (fd 0)
char *fgets(char *buf, int size, FILE *stream) {
    (void)stream;
    if (!buf || size <= 0) return NULL;
    int used = 0;
    while (used < size - 1) {
        char c;
        if (read(0, &c, 1) != 1) break;
        buf[used++] = c;
        if (c == '\n') break;
    }
    if (used == 0) return NULL;
    buf[used] = '\0';
    return buf;
}

static void puts_to(int fd, const char *s) {
    size_t n = 0;
    while (s[n]) ++n;
    (void)write(fd, s, n);
}

// minimal fprintf supporting only %s
int fprintf(FILE *stream, const char *format, ...) {
    int fd = stream == stderr ? 2 : 1;
    va_list args;
    va_start(args, format);
    int written = 0;
    for (const char *p = format; *p; ++p) {
        if (*p == '%' && p[1] == 's') {
            const char *s = va_arg(args, const char *);
            if (s) puts_to(fd, s);
            ++p;
        } else {
            (void)write(fd, p, 1);
        }
        ++written;
    }
    va_end(args);
    return written;
}

// simple bump allocator (free is a no-op)
void *malloc(size_t size) {
    size = (size + sizeof(void *) - 1) & ~(sizeof(void *) - 1); // align to pointer size
    if (size == 0) size = sizeof(void *);
    if (size > sizeof(heap) - heap_used - sizeof(alloc_header_t)) return NULL;
    alloc_header_t *header = (alloc_header_t *)(heap + heap_used);
    heap_used += sizeof(*header) + size;
    header->size = size;
    return header + 1;
}

void free(void *ptr) { (void)ptr; }

void *realloc(void *ptr, size_t size) {
    if (!ptr) return malloc(size);
    if (size == 0) return NULL;
    alloc_header_t *old = (alloc_header_t *)ptr - 1;
    void *replacement = malloc(size);
    if (!replacement) return NULL;
    size_t count = old->size < size ? old->size : size;
    unsigned char *to = replacement;
    const unsigned char *from = ptr;
    for (size_t i = 0; i < count; ++i) to[i] = from[i];
    return replacement;
}

// process control syscalls
pid_t fork(void) { return (pid_t)syscall3(57, 0, 0, 0); }

int execve(const char *path, char *const argv[], char *const envp[]) {
    return (int)syscall3(59, (long)path, (long)argv, (long)envp);
}

pid_t waitpid(pid_t pid, int *status, int options) {
    return (pid_t)syscall4(61, pid, (long)status, options, 0);
}

void _exit(int status) {
    (void)syscall3(60, status, 0, 0);
    for (;;) { }
}
