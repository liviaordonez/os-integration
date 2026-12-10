#include "slab_allocator.h"
#include "buddy_allocator.h"
#include <stddef.h>

int slab_buddy_ready;

void slab_bootstrap_init(void) {
    free_ptr = dram;
    slab_buddy_ready = 0;
}

void slab_init(void) {
    buddy_init();
}

void slab_allocator_init(slab_allocator_t *allocator, int size) {
    allocator->objsize = size;
}

void *slab_obj_alloc(slab_allocator_t allocator) {
    if (slab_buddy_ready) return buddy_obj_alloc(allocator.objsize);
    if (!free_ptr || allocator.objsize <= 0 ||
        (char *)free_ptr + allocator.objsize > (char *)dram + mem_size)
        return NULL;
    void *result = free_ptr;
    free_ptr = (char *)free_ptr + allocator.objsize;
    return result;
}

void slab_obj_free(slab_allocator_t allocator, void *obj) {
    if (slab_buddy_ready) buddy_obj_free(allocator.objsize, obj);
}
