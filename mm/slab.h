#ifndef SLAB_H
#define SLAB_H
#include "common.h"

struct slab; //Buddy page that will be splitted in smaller slots (of the same dimension)

struct kmem_cache { //It groups all of the slab of a certain dimension
    size_t object_size, stride; //Real object size and minimum size of memory allocated for that object
    struct slab *partial; //List of slabs that have at least a free slot
    size_t live_slabs, live_objects; //Slabs and objects still allocated
};

//The cache storage struct lives at the start of the block and exists as long as there is a block allocated in that page. The cache has to outlive its content and it has to be initialized once before using it.
int kmem_cache_init(struct kmem_cache *c, size_t object_size); //Initialize the cache c for and object sized object_size
void *kmem_cache_alloc(struct kmem_cache *c); //Returns a free slot for this size. If no partial list has been allocated yet or this is full, then a new page will be requested to the buddy allocator and splitted accordingly.
int kmem_cache_free(struct kmem_cache *c, void *p); //Frees the p slot in its slab list. If said list is free then it is returned to the buddy allocator.
int kmem_cache_destroy(struct kmem_cache *c); //Destroys the cache (only if there are no live_objects anymore)

void slab_init(void); //Prepares the internal caches used by kmalloc (to be called once after buddy_init())

#endif