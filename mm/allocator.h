#ifndef allocator_h
#define allocator_h

#include "lib/common.h"
#include "mm/memory.h"

//defined using char to work in bytes and have the location of the single byte
extern uint8_t __ram_start__[];
extern uint8_t __ram_size__[]; //the array decays to a pointer to the start of this section
extern uint8_t __ram_end__[];
extern uint8_t __stack_top__[];
extern uint8_t __bss_start__[]; //"the value at the 0th byte of the .bss section"
extern uint8_t __bss_end__[];
extern uint8_t __free_ram__[];

void allocator_init(void);

paddr_t alloc_pages(uint64_t n);
int free_pages(paddr_t paddr, uint64_t n);

void *kmalloc(size_t n); //Generic allocation 1..2048 bytes, 16-byte alignment, not zeroed
int kfree(void *p); //Frees a pointer got from kmalloc. NULL succeds

#endif