#include <stdio.h>
#include <stddef.h>

#define HEAP_SIZE (1024 * 1024)

typedef struct BlockHeader {
    size_t size;
    int is_free;
    struct BlockHeader *next;
} MemoryBlock;

static unsigned char memoryPool[HEAP_SIZE];
static MemoryBlock *heap_head = NULL;

static size_t align_size(size_t size) {
    size_t alignment = sizeof(void *);
    size_t remainder = size % alignment;

    if (remainder == 0) {
        return size;
    }

    return size + (alignment - remainder);
}

static int pointer_is_in_heap(const void *ptr) {
    const unsigned char *byte_ptr = (const unsigned char *) ptr;

    return byte_ptr >= memoryPool && byte_ptr < memoryPool + HEAP_SIZE;
}

static void print_memory_layout(void) {
    MemoryBlock *current = heap_head;

    printf("Memory layout: ");
    while (current != NULL) {
        printf("[%s:%zu]", current->is_free ? "FREE" : "USED", current->size);
        if (current->next != NULL) {
            printf(" ");
        }
        current = current->next;
    }
    printf("\n");
}

static void split_block(MemoryBlock *block, size_t requested_size) {
    unsigned char *block_start = (unsigned char *) block;
    MemoryBlock *new_block;
    size_t remaining_size;

    if (block == NULL) {
        return;
    }

    if (block->size <= requested_size + sizeof(MemoryBlock)) {
        return;
    }

    /* Split a large free block into:
       1. the used block we return to the caller
       2. a smaller free block that stays on the list
       This is where fragmentation can begin, because one region becomes
       multiple independent pieces. */
    remaining_size = block->size - requested_size - sizeof(MemoryBlock);
    new_block = (MemoryBlock *) (block_start + sizeof(MemoryBlock) + requested_size);

    new_block->size = remaining_size;
    new_block->is_free = 1;
    new_block->next = block->next;

    block->size = requested_size;
    block->next = new_block;
}

static void coalesce_free_blocks(void) {
    MemoryBlock *current = heap_head;

    while (current != NULL && current->next != NULL) {
        unsigned char *current_end =
            (unsigned char *) current + sizeof(MemoryBlock) + current->size;

        /* If two neighboring blocks are both free and physically adjacent in
           our array, merge them into one larger block. This reduces external
           fragmentation and makes future large allocations more likely. */
        if (current->is_free &&
            current->next->is_free &&
            current_end == (unsigned char *) current->next) {
            current->size += sizeof(MemoryBlock) + current->next->size;
            current->next = current->next->next;
            continue;
        }

        current = current->next;
    }
}

void init_heap(void) {
    heap_head = (MemoryBlock *) memoryPool;
    heap_head->size = HEAP_SIZE - sizeof(MemoryBlock);
    heap_head->is_free = 1;
    heap_head->next = NULL;

    printf("Heap initialized with %zu bytes.\n", (size_t) HEAP_SIZE);
    print_memory_layout();
}

void *my_malloc(size_t size) {
    MemoryBlock *current;
    size_t aligned_size;

    if (size == 0 || heap_head == NULL) {
        return NULL;
    }

    aligned_size = align_size(size);
    current = heap_head;

    /* First-fit allocation:
       walk the block list from the front and use the first free block that is
       large enough. If the block is bigger than needed, split it. */
    while (current != NULL) {
        if (current->is_free && current->size >= aligned_size) {
            printf("Allocating %zu bytes\n", size);
            split_block(current, aligned_size);
            current->is_free = 0;

            printf("Allocated %zu bytes.\n", size);
            print_memory_layout();

            return (unsigned char *) current + sizeof(MemoryBlock);
        }
        current = current->next;
    }

    printf("Allocation of %zu bytes failed.\n", size);
    print_memory_layout();
    return NULL;
}

void my_free(void *ptr) {
    MemoryBlock *block;

    if (ptr == NULL) {
        return;
    }

    if (!pointer_is_in_heap(ptr)) {
        printf("Ignored free outside the custom heap.\n");
        print_memory_layout();
        return;
    }

    block = (MemoryBlock *) ((unsigned char *) ptr - sizeof(MemoryBlock));
    block->is_free = 1;

    coalesce_free_blocks();

    printf("Freed block.\n");
    print_memory_layout();
}

int main(void) {
    void *a;
    void *b;
    void *c;
    void *d;

    init_heap();

    printf("\nAllocation phase:\n");
    a = my_malloc(120);
    b = my_malloc(200);
    c = my_malloc(80);

    printf("\nFree middle block to create fragmentation:\n");
    my_free(b);

    printf("\nAllocate a smaller block into the fragmented gap:\n");
    d = my_malloc(96);

    printf("\nFree neighboring blocks so they can merge:\n");
    my_free(c);
    my_free(d);

    printf("\nFree the first block to restore one large region:\n");
    my_free(a);

    return 0;
}
