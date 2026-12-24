#ifndef buddy_h
#define buddy_h

#include "common.h"
#define PAGE_SIZE 4096ULL

void buddy_init();
paddr_t buddy_alloc_pages(uint64_t order);
int buddy_free_pages(paddr_t paddr, uint64_t order);

#endif