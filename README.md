# Custom Memory Allocator in C

This project implements a small custom memory allocator in C using a fixed-size static memory pool instead of the system `malloc` and `free`.

## What It Demonstrates

- Manual heap management inside a 1 MB static array
- A linked list of memory blocks
- First-fit allocation
- Block splitting during allocation
- Block coalescing during free
- Memory fragmentation and recovery
- Memory layout visualization after every operation

## Memory Model

The allocator uses a single static array as its heap:

```c
static unsigned char memoryPool[HEAP_SIZE];
```

Each region inside the pool starts with a `MemoryBlock` header:

```c
typedef struct BlockHeader {
    size_t size;
    int is_free;
    struct BlockHeader *next;
} MemoryBlock;
```

Each block stores:

- `size`: usable bytes in the block
- `is_free`: whether the block is available
- `next`: pointer to the next block in the list

## Functions

### `init_heap()`

Initializes the full memory pool as one large free block.

### `my_malloc(size_t size)`

- Aligns the requested size
- Scans the block list using first-fit allocation
- Reuses the first free block large enough
- Splits the block if it is bigger than needed
- Marks the selected block as used
- Prints the memory layout

### `my_free(void *ptr)`

- Marks the block as free
- Merges adjacent free blocks
- Prints the memory layout

## Fragmentation and Merging

Fragmentation happens when freed space becomes separated into smaller pieces between used blocks.

Example:

```text
[USED:120] [FREE:200] [USED:80] [FREE:1048080]
```

Even though there is free memory, it may be split across different regions.

Coalescing fixes this by merging neighboring free blocks back into larger continuous blocks.

## Build and Run

Using GCC:

```bash
gcc -Wall -Wextra -Werror -std=c11 main.c -o allocator_demo.exe
./allocator_demo.exe
```

On PowerShell:

```powershell
gcc -Wall -Wextra -Werror -std=c11 main.c -o allocator_demo.exe
& .\allocator_demo.exe
```

## Demo Flow

The `main()` function demonstrates:

1. Initializing the heap
2. Allocating several blocks
3. Freeing a middle block to create fragmentation
4. Allocating a smaller block into that gap
5. Freeing neighboring blocks to trigger merging
6. Restoring the heap to one large free block

## Notes

- No system `malloc` or `free` is used for allocation logic
- Everything is managed inside the custom memory pool
- The implementation is intentionally simple and educational
