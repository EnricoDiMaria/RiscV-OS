#include "mm/buddy.h"
#include "lib/common.h"
#include "kernel/kernel.h"

extern uint8_t __ram_start__[]; 
extern uint8_t __ram_end__[];
extern uint8_t __free_ram__[];

#define BUDDY_MAX_ORDER 15 //2^15 gives 32768 (number of pages in this system): for the buddy allocator this number means the finest subdivision of memory, rapresented by the leafs of the tree
#define BUDDY_PAGE_COUNT (1ULL << BUDDY_MAX_ORDER) //to calculate 2^15
#define BUDDY_BITMAP_BYTES ((2 * BUDDY_PAGE_COUNT + 7) / 8) //it calculates total nodes count, round up that number and expresses it in bytes (/8)

static uint8_t buddy_bitmap[BUDDY_BITMAP_BYTES];//buddy map is placed in the .bss section, before __free_ram__ (static allocation of the bitmap)
static uint8_t allocated[BUDDY_PAGE_COUNT]; //one byte per page, placed in .bss before __free_ram__; stores (order + 1) at the first page of each allocated block (0 elsewhere) to validate free calls

static paddr_t ram_base;
static paddr_t ram_end;
static paddr_t buddy_start;
static size_t free_pages;
static int initialized = 0;


struct free_block { //it is saved in the start of each free block and will get overwritten when the block is used (no memory is wasted for headers)
    struct free_block *prev;
    struct free_block *next;
};

static struct free_block *free_list[BUDDY_MAX_ORDER + 1];// to quickly find a free block of a certain dimension (per order). E.g. free_list[1] points to the first free block with that size

#define PAGE_INDEX(x) (((paddr_t)(x) - (paddr_t)__ram_start__) / PAGE_SIZE)
#define PAGE_ADDR(idx) (ram_base + ((size_t)(idx) * PAGE_SIZE))
#define INDEX(x) ((x)/8)
#define BIT(x) ((x)%8)
#define BUDDY(x) ((x)^1u) //index in bitmap
#define BUDDY_PAGE_INDEX(p, order) (PAGE_INDEX(p) ^ (1ULL << (order))) //number of the first page
#define BUDDY_ADDR(p, order) (PAGE_ADDR(BUDDY_PAGE_INDEX(p, order))) //address
#define NODE(paddr, order) ((BUDDY_PAGE_COUNT >> (order)) + (PAGE_INDEX(paddr) >> (order)))

static void bitmap_set(uint64_t n){ //a block set to 1 is usable
    int index = INDEX(n);
    int offset = BIT(n);
    buddy_bitmap[index] |= 1<<offset;
}

static void bitmap_clear(uint64_t n) {
    int index = INDEX(n);
    int offset = BIT(n);
    buddy_bitmap[index] &= ~(1u << offset); // creates a bitmask with a 0 at 'offset' and 1 elsewhere, then uses bitwise AND to clear only that specific bit
}

static uint8_t bitmap_get(uint64_t n) {
    int index = INDEX(n);
    int offset = BIT(n);
    return (buddy_bitmap[index] >> offset) & 1u;
}

static void free_list_add(paddr_t paddr, unsigned order) { //insert a free block in the list of its order (insertion at the beginnning)
    struct free_block *block = (struct free_block *)paddr; // with this cast we can use the first bytes as prev and next

    block->prev = NULL;
    block->next = free_list[order];

    if (block->next != NULL)
        block->next->prev = block;

    free_list[order] = block;

    bitmap_set(NODE(paddr, order));
}

static void free_list_remove(paddr_t p, unsigned order) { //simple removal of an element in a double linked list
    struct free_block *b = (struct free_block *)p;
    
    if (b->prev) b->prev->next = b->next;
    else free_list[order] = b->next;
    
    if (b->next) b->next->prev = b->prev;
    
    bitmap_clear(NODE(p, order)); //the block is now allocated so it have to be set to used in the bitmap
}

void buddy_init(void) {
    paddr_t base = (paddr_t)__ram_start__;
    paddr_t end = (paddr_t)__ram_end__;
    paddr_t first_free = (paddr_t)__free_ram__;

    if (initialized || base == 0 || end < base ||
        end - base != BUDDY_PAGE_COUNT * PAGE_SIZE ||
        (base & (PAGE_SIZE - 1)) ||
        (first_free & (PAGE_SIZE - 1)) ||
        first_free < base || first_free > end) {
        PANIC("invalid buddy initialization");
        return;
    }

    ram_base = base;
    ram_end = end;
    buddy_start = first_free; //start of memory handled by the buddy allocator (to know that before this variable the values should not be touched because they belong to the kernel and not the allocator)
    memset(buddy_bitmap, 0, sizeof buddy_bitmap);
    memset(free_list, 0, sizeof free_list);
    memset(allocated, 0, sizeof allocated); //it should not be necessary as they are already set to zero when the .bss section is set to zero at the boot of the kernel, but it is safer
    free_pages = (end - first_free) / PAGE_SIZE;


    for (paddr_t p = first_free; p < end;) { //partition the whole free physical RAM into the largest possible aligned blocks
        size_t remaining = (end - p) / PAGE_SIZE;

        unsigned order = BUDDY_MAX_ORDER;

        while (order > 0) { //greedily find the largest order that fits and satisfies natural buddy alignment
            size_t block_pages = 1ULL << order;

            //a block of 2^order pages must fit in the remaining space and its starting page index must be a multiple of 2^order
            if (block_pages <= remaining && (PAGE_INDEX(p) & (block_pages - 1)) == 0)
                break;
            order--;
        }

        free_list_add(p, order); //register the block in the corresponding order's free list

        p += (1ULL << order) * PAGE_SIZE; //advance cursor past the newly added block
    }
    initialized=1;
}

paddr_t buddy_alloc_pages(uint64_t requested){  //allocates a number of pages equal to 2^order
    if (!initialized || requested > BUDDY_MAX_ORDER) return 0;
    
    unsigned order = (unsigned)requested;
    unsigned found = order;
    while(found <= BUDDY_MAX_ORDER && !free_list[found]) found++; //if a page for the requested order is available good, if not the next (bigger) available one is used
    if (found > BUDDY_MAX_ORDER) return 0;

    paddr_t p = (paddr_t)free_list[found];
    free_list_remove(p, found);
    
    while (found > order) { //if the block found is bigger then the one requested then it is splitted in half each time: the left side is kept, the right side is put in the free list
        found--;
        paddr_t right = p + (1ULL << found) * PAGE_SIZE;
        free_list_add(right, found);
    }

    allocated[PAGE_INDEX(p)] = (uint8_t)(order+1);
    free_pages -= 1ULL << order;
    return p;
}

int buddy_is_allocated(paddr_t p, unsigned order) {
    if (!initialized || order > BUDDY_MAX_ORDER ||
        p < buddy_start || p >= ram_end ||
        ((p - ram_base) & (PAGE_SIZE - 1))) return 0;

    size_t index = PAGE_INDEX(p);
    size_t pages = 1ULL << order;
    return (index & (pages - 1)) == 0 && //p is the start of the block
           pages <= (ram_end - p) / PAGE_SIZE && // the block does not exceed the end of the ram
           allocated[index] == order + 1;
}

int buddy_free_pages(paddr_t p, uint64_t requested) {
    if (requested > BUDDY_MAX_ORDER) return 0;
    
    unsigned order = (unsigned)requested;
    
    if (!buddy_is_allocated(p, order)) return 0;
    
    allocated[PAGE_INDEX(p)] = 0;
    free_pages += 1ULL << order;
    
    while (order < BUDDY_MAX_ORDER) {
        if (!bitmap_get(BUDDY(NODE(p, order)))) break;        
        paddr_t other = BUDDY_ADDR(p, order);
        free_list_remove(other, order); //the buddy is removed because it will now join p to form a bigger block
        if (other < p) p = other; //the block always starts from the lower address (in case p is the right buddy)
        order++;
    }
    free_list_add(p, order);
    return 1;
}













//test
void buddy_test_coalescing(void) {
    printf("=== Buddy Coalescing Test ===\n");
    size_t initial_free = free_pages;

    /* 1. Allocate two single pages (order 0) */
    paddr_t a = buddy_alloc_pages(0);
    paddr_t b = buddy_alloc_pages(0);
    printf("Alloc: a=0x%x, b=0x%x | free_pages=%d (expected %d)\n",
           a, b, free_pages, initial_free - 2);

    if (a == 0 || b == 0) {
        printf("FAIL: allocation returned 0\n");
        return;
    }

    if (b != BUDDY_ADDR(a, 0)) {
        printf("NOTE: a and b are not buddies (check split order)\n");
    }

    /* 2. Free 'b' (right) then 'a' (left): they should coalesce back up */
    printf("Freeing b (0x%x)...\n", b);
    buddy_free_pages(b, 0);
    printf("After free(b): free_list[0]=0x%x, free_pages=%d\n",
           (paddr_t)free_list[0], free_pages);

    printf("Freeing a (0x%x)...\n", a);
    buddy_free_pages(a, 0);
    printf("After free(a): free_pages=%d (expected %d)\n",
           free_pages, initial_free);

    for (unsigned o = 0; o <= 4; o++) {
        printf("  free_list[%d] = 0x%x\n", o, (paddr_t)free_list[o]);
    }

    if (free_pages == initial_free &&
        free_list[0] == NULL && free_list[1] == NULL &&
        free_list[2] == NULL && free_list[3] == NULL) {
        printf("PASS: full coalescing back to order 4!\n");
    } else {
        printf("FAIL: blocks did not fully coalesce.\n");
    }

    /* 3. Safety checks: double-free, wrong order, inner address */
    int r1 = buddy_free_pages(a, 0);
    paddr_t c = buddy_alloc_pages(2);
    int r2 = buddy_free_pages(c, 1);
    int r3 = buddy_free_pages(c + PAGE_SIZE, 2);
    buddy_free_pages(c, 2);

    printf("Invalid frees rejected (all should be 0): double=%d, wrong_order=%d, inner_addr=%d\n",
           r1, r2, r3);
    printf("Final free_pages=%d (expected %d)\n", free_pages, initial_free);
}