#ifndef buddy_h
#define buddy_h

#include "lib/common.h"
#include "mm/memory.h"

void buddy_init();
paddr_t buddy_alloc_pages(uint64_t order);
int buddy_free_pages(paddr_t paddr, uint64_t order);
void buddy_test_coalescing(void);

#endif