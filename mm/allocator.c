#include "mm/allocator.h"
#include "mm/buddy.h"
#include "mm/slab.h"
#include "lib/math.h"

paddr_t alloc_pages(uint64_t n){
    return buddy_alloc_pages(power2exp(n));
}

void allocator_init(void) {
    buddy_init();
    //buddy_test_coalescing();
}