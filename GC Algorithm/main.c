
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

#define HEAP_SIZE 2048
#define SAFETY_THRESHOLD 64


// Structure representing a memory block
typedef struct Block {
    size_t size;          // Total block size (header + data)
    int free;             // 1 = free block, 0 = allocated block
    int marked;           // 1 = reachable object, 0 = not marked
    struct Block *next;   // Pointer to the next free block
    struct Block *prev;   // Pointer to the previous free block
} Block;


// Structure representing an object stored in the heap
typedef struct Object {
    int id;               // Object identifier
    struct Object *child; // Pointer to another object
} Object;


// Sentinel node: marks the beginning and end of the circular free list
Block head;


// Pointer to the beginning of our simulated heap
char *heap;


// Size of the block header (metadata)
#define HEADER_SIZE sizeof(Block)


// Round the requested size up to a suitable memory alignment
#define ALIGN_SIZE(n) \
    (((n) + sizeof(max_align_t) - 1) / sizeof(max_align_t)) * sizeof(max_align_t)


// ======================================================
// INITIALIZE HEAP
// Create the heap and initialize the free list
// ======================================================
void initializeHeap(void) {

    // Reserve 2048 bytes from the system for our simulated heap
    heap = malloc(HEAP_SIZE);

    // Check whether memory allocation succeeded
    if (heap == NULL) {
        printf("Heap allocation failed!\n");
        exit(1);
    }

    // Initialize the sentinel node (HEAD)
    head.size = 0;
    head.free = 0;
    head.marked = 0;

    // The entire heap initially represents one free block
    Block *first = (Block *)heap;

    first->size = HEAP_SIZE;
    first->free = 1;
    first->marked = 0;

    // Make the first block point to HEAD in both directions
    first->next = &head;
    first->prev = &head;

    // Make HEAD point to the first free block
    head.next = first;
    head.prev = first;
}


// ======================================================
// INSERT FREE BLOCK
// Insert a released block at the beginning of the free list
// ======================================================
void insertFreeBlock(Block *p) {

    // Mark the block as free
    p->free = 1;

    // Connect the new block to the old first block
    p->next = head.next;

    // Connect the new block backward to HEAD
    p->prev = &head;

    // Update the old first block's previous pointer
    head.next->prev = p;

    // Make the new block the first block in the free list
    head.next = p;
}


// ======================================================
// ALLOCATE
// Find a free block and reserve memory for an object
// ======================================================
void *Allocate(size_t length) {

    Block *p;  // Points to the free block currently being examined
    Block *q;  // Points to the remaining free block after splitting

    // Align the requested data size
    size_t l = ALIGN_SIZE(length);

    // Total required size = aligned data + header
    size_t t = l + HEADER_SIZE;

    // Minimum size required to split the current block
    size_t t1 = l + SAFETY_THRESHOLD;

    int f = 0; // f = 0: allocation failed; f = 1: allocation succeeded

    // Start searching from the first free block
    p = head.next;

    // Continue while we haven't reached HEAD and allocation hasn't succeeded
    while (p != &head && !f) {

        // CASE 1: The block is large enough to split
        if (p->size >= t1) {

            // Calculate the size of the remaining free block
            size_t nl = p->size - t;

            // Set the size of p to the requested total size
            p->size = t;

            // Calculate where the remaining block q starts in memory
            q = (Block *)((char *)p + t);

            // Initialize the remaining free block
            q->size = nl;
            q->free = 1;
            q->marked = 0;

            // Replace p with q in the free list:
            // q takes the position previously occupied by p
            q->next = p->next;
            q->prev = p->prev;

            // Update the neighboring blocks to point to q
            p->prev->next = q;
            p->next->prev = q;

            // p is now allocated, so it is no longer in the free list
            p->free = 0;
            p->marked = 0;

            // Indicate that allocation succeeded
            f = 1;
        }

        // CASE 2: The block is large enough, but cannot be split
        else if (p->size >= t) {

            // Remove p from the free list by connecting its neighbors
            p->prev->next = p->next;
            p->next->prev = p->prev;

            // Mark p as allocated
            p->free = 0;
            p->marked = 0;

            // Indicate that allocation succeeded
            f = 1;
        }

        // CASE 3: The current block is too small
        else {

            // Move to the next free block and try again
            p = p->next;
        }
    }

    // If f is still 0, no suitable free block was found
    if (!f) {
        printf("Error: No space left in the heap!\n");
        return NULL;
    }

    // Return the address after the header (the usable data area)
    return (char *)p + HEADER_SIZE;
}


// ======================================================
// MARK
// Mark all objects reachable from the root
// ======================================================
void Mark(Object *obj) {

    // Stop if the object pointer is NULL
    if (obj == NULL)
        return;

    // Get the block header from the object's data address
    // The header is located immediately before the object
    Block *p = (Block *)((char *)obj - HEADER_SIZE);

    // If already marked, stop to avoid marking it twice
    if (p->marked)
        return;

    // Mark this object as reachable
    p->marked = 1;

    printf("Marking object %d\n", obj->id);

    // Recursively mark the object referenced by child
    Mark(obj->child);
}


// ======================================================
// SWEEP
// Find allocated objects that were not marked and free them
// ======================================================
void Sweep(void) {

    // Start at the beginning of the physical heap
    Block *p = (Block *)heap;

    // Calculate the address immediately after the heap
    Block *end = (Block *)(heap + HEAP_SIZE);

    printf("\n--- Sweep phase ---\n");

    // Visit every physical block in the heap
    while (p < end) {

        // Only examine allocated blocks
        if (!p->free) {

            // An allocated block that is not marked is unreachable
            if (!p->marked) {

                printf("Collecting object at %p\n", (void *)p);

                // Return the unreachable block to the free list
                insertFreeBlock(p);
            }
            else {

                // The object is reachable; keep it
                // Reset its mark for the next garbage collection
                p->marked = 0;
            }
        }

        // Move to the next physical block using the current block size
        p = (Block *)((char *)p + p->size);
    }
}


// ======================================================
// GARBAGE COLLECTOR
// Execute the Mark phase followed by the Sweep phase
// ======================================================
void GarbageCollector(Object *root) {

    printf("\n--- Mark phase ---\n");

    // Phase 1: Mark all objects reachable from root
    Mark(root);

    // Phase 2: Collect all allocated objects that were not marked
    Sweep();

    printf("\nGarbage collection finished!\n");
}


// ======================================================
// DISPLAY FREE LIST
// Display all blocks currently available for allocation
// ======================================================
void displayFreeList(void) {

    // Start from the first free block
    Block *p = head.next;

    printf("\nFree blocks:\n");

    // Continue until we reach the sentinel node
    while (p != &head) {

        // Print the address and size of the current free block
        printf("Address: %p | Size: %zu bytes\n",
               (void *)p, p->size);

        // Move to the next free block
        p = p->next;
    }
}


// ======================================================
// CREATE OBJECT
// Allocate memory and initialize a new object
// ======================================================
Object *createObject(int id) {

    // Request enough memory for one Object structure
    Object *obj = (Object *)Allocate(sizeof(Object));

    // If allocation failed, return NULL
    if (obj == NULL)
        return NULL;

    // Initialize the object's identifier
    obj->id = id;

    // Initially, the object doesn't reference another object
    obj->child = NULL;

    // Return the address of the created object
    return obj;
}


// ======================================================
// MAIN
// Test the allocation and garbage collection
// ======================================================
int main(void) {

    // Create and initialize the simulated heap
    initializeHeap();

    // Create four objects using our Allocate function
    Object *A = createObject(1);
    Object *B = createObject(2);
    Object *C = createObject(3);
    Object *D = createObject(4);

    // Check that all four objects were created successfully
    if (!A || !B || !C || !D) {
        printf("Object creation failed.\n");

        // Release the simulated heap before exiting
        free(heap);
        return 1;
    }

    // Create references: A points to B, and B points to C
    A->child = B;
    B->child = C;

    // Root is the starting reference for garbage collection
    Object *root = A;

    printf("Objects created: A, B, C, D\n");

    // Display the free memory blocks before garbage collection
    displayFreeList();


    // ==============================================
    // FIRST GARBAGE COLLECTION
    // A, B and C are reachable.
    // D is unreachable and will be collected.
    // ==============================================
    printf("\n===== FIRST GARBAGE COLLECTION =====\n");

    GarbageCollector(root);

    // Display the free list after collecting D
    displayFreeList();


    // Remove the reference from A to B
    A->child = NULL;


    // ==============================================
    // SECOND GARBAGE COLLECTION
    // Only A is reachable from root.
    // B and C become unreachable and will be collected.
    // D is already free.
    // ==============================================
    printf("\n===== SECOND GARBAGE COLLECTION =====\n");

    GarbageCollector(root);

    // Display the free list after collecting B and C
    displayFreeList();


    // Release the entire simulated heap back to the system
    free(heap);

    return 0; // Program finished successfully
}
