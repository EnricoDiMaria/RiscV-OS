#include "mm/allocator.h"
#include "mm/buddy.h"
#include "mm/slab.h"
#include "lib/math.h"

extern uint8_t __ram_start__[], __ram_end__[];

static int valid_page_count(uint64_t n) { //Check that the number of pages required is 0<n<MAX_PAGES
    uint64_t total_pages = ((paddr_t)__ram_end__ - (paddr_t)__ram_start__) / PAGE_SIZE;
    return n > 0 && n <= total_pages;
}

paddr_t alloc_pages(uint64_t n){
    if (!valid_page_count(n)) return 0;

    unsigned order = power2exp(n);
    paddr_t p = buddy_alloc_pages(order);
    if (p) memset((void *)p, 0, (1ULL << order) * PAGE_SIZE);
    return p;
}

int free_pages_n(paddr_t p, uint64_t n) {
    if (!valid_page_count(n)) return 0;

    unsigned order = power2exp(n);
    return buddy_free_pages(p, order);
}

void allocator_init(void) {
    buddy_init();
    //buddy_test_coalescing();
    slab_init();
}