/* 
FILE: pages.c
DESCRIPTION: Source code for page implementation including helper functions and globals
Kellen Grossenbacher
CPSC 3220
2026 March 25
Project 3
*/

#include "pages.h"

page_header *free_pages[NUM_SIZE_CLASSES] = {NULL}; // Initialize pointers for original pages, set to NULL until individual pages get setup
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER; // Initialize lock for atomic allocations

/*
DESCRIPTION: Helper function to determine what slot size is needed for allocation. Counts leading zeros of parameter size to map it to a slot size (ex. size = 6 will get mapped to 2^3 slot size page)
PARAMETERS:  size - allocation size to be classified
RETURNS: A maginitude of 2^x size_t value (in between 2^1and 2^10)
*/
size_t size_classifier(size_t size) {
    if (size <= 2) return 2;
    return 1 << (32 - __builtin_clz(size - 1));
}

/*
DESCRIPTION: Helper function to find the page of the correct slot_size in the free_pages list
PARAMETERS: slot_size - A power of 2 (between 2^1 and 2^10) slot size value used to identify correct page
RETURNS: integer value used to index free_pages and obtain page of correct slot_size
*/
int size_to_index(int slot_size) {
    return (31 - __builtin_clz(slot_size)) - 1;
}

/*
DESCRIPTION: Masks the offset of the address passed in to obtain the address of the beginning of the page (front of header struct)
PARAMETERS: ptr - an address (usually of a individual frame in a page) to be masked
RETURNS: The address of the start of the page (the front of the pages page_header) that the parameter address lives in
*/
page_header *page_finder(void *ptr) {
    return (page_header *)((uintptr_t)ptr & ~(uintptr_t)(PAGESIZE - 1));
}

/*
DESCRIPTION: Helper function to initalize a new page of a specified slot_size
PARAMETERS: slot_size - integer value of the size of the slots in the page so page can be split up properly
RETURNS: page - the address of the start of the page (start of the page_header)
*/
page_header *init_page(int slot_size) {
    // Map an entire page, will get split up later
    page_header *page = mmap(NULL, PAGESIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    
    if (page == MAP_FAILED) return NULL;

    // Store information about page in the page_header attributes
    page->slot_size = slot_size;
    page->num_slots = (PAGESIZE - sizeof(page_header)) / slot_size; // Divide the total size of page (subtract off memory used for page_header) and divide by slot_size to determine number of available slots
    page->num_free = page->num_slots; // Number of free slots is initially the same as the total number of slots
    page->next = NULL; // Next pointer used to move to another page of same slot_size if that page->num_free = 0

    // Store the first offset which is just the end of the page_header
    uint16_t first_offset = sizeof(page_header);

    // Iterate through all slots besides the last slot in page
    for (int i = 0; i < page->num_slots - 1; i++) {
        uint16_t this_offset = first_offset + i * slot_size; // Another offset, used to dereference the first 2 bytes of the slot
        uint16_t next_offset = first_offset + (i + 1) * slot_size; // Offset to store the address of the start of the next slot that the previous slot will point to
        *(uint16_t *)((char *)page + this_offset) = next_offset; // Store the offset (2 bytes) portion of the next slot in the previous slots first 2 bytes
    }

    // Another offset to obtain the address of the start of the last slot in the page
    uint16_t last_offset = first_offset + (page->num_slots - 1) * slot_size;
    *(uint16_t *)((char *)page + last_offset) = 0; // Store 0 in the offset of the next slot as there is not a next slot to point to

    page->free_list = first_offset; // Store the address of the start of the first slot in the free list
    return page;
}

/*
DESCRIPTION: Alternate malloc function used for any allocations greater than 1024
PARAMETERS: size - size of allocation needed
RETURNS: pointer to start of mapped chunk of memory
*/
void *malloc_large(size_t size) {
    size_t total = size + sizeof(large_header); // Total allocation size (size + size of large_header struct)
    size_t alloc_size = (total + PAGESIZE - 1) / PAGESIZE * PAGESIZE; // Calculate the amount of pages (in bytes) needed for this allocation
    
    // Map the chunk of memory needed for the large allocation, will be a full page or more
    large_header *header = mmap(NULL, alloc_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (header == MAP_FAILED) return NULL;

    // Store allocation size for easier freeing later
    header->size = alloc_size;
    // Set slot_size to 0 to flag this as a large allocation
    header->slot_size = 0;

    // Return the start of usable memory (where large_header ends)
    return (char *)header + sizeof(large_header);
}
/*
DESCRIPTION: Alternate free function used for freeing large chunks of memory (> 1024)
PARAMETERS: ptr - address of the start of the memory chunk
RETURNS: void
*/
void free_large(void *ptr) {
    large_header *header = (large_header *)((char *)ptr - sizeof(large_header)); // Backtrack past the header so everything including header gets freed

    // Unmap the whole memory chunk
    munmap(header, header->size);
}



