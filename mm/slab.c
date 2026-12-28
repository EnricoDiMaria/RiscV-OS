#include "slab.h"
#include "buddy.h"

#define SLAB_ALIGN 16ULL //Header and slots have to aligned on 16 byte (64 bit RISCV ABI)
#define SLAB_MAGIC 0x534c4142ULL //It's the "SLAB" string, used to check that the pointer actually comes from a previously allocated slab pointer
#define CLASS_COUNT 8u //Sizes

#define HEADER_SIZE ((sizeof(struct slab)+SLAB_ALIGN -1) & ~(SLAB_ALIGN - 1)) //To round the size up to the next multiple of 16

struct slot { struct slot *next; }; //Allocated at the start of the free blocks
struct slab { //Header at the start of the page
    uint64_t magic;
    struct kmem_cache *owner;
    struct slab *prev, *next;
    struct slot *free;
    size_t capacity, inuse;
    uint8_t used[32]; //Small bitmap. Maximum 256 slots (bits) because the minimum size is 16 byte in the 4Kb page
};