/* 
FILE: allocator.c
DESCRIPTION: Source code for shared library that reimplements malloc,calloc, realloc, and free using mmap
Kellen Grossenbacher
CPSC 3220
2026 March 25
Project 3
*/

#include "pages.h"
#include "allocator.h"
/*
DESCRIPTION: Shared library version of malloc
PARAMETERS: size - size of allocation needed
RETURNS: slot - pointer to start of usable memory (after offset pointer) of the slot that this allocation will use
*/
void *malloc(size_t size) {
    if (size == 0) return NULL;

    // Obtain lock before allocation to ensure atomicity
    pthread_mutex_lock(&lock);

    // If allocation size is greater than the threshold, use malloc_large helper function instead
    if (size > LARGE_THRESHOLD) {
        void *ptr = malloc_large(size);
        pthread_mutex_unlock(&lock);
        return ptr;
    }

    size_t slot_size = size_classifier(size); // Classify allocation size to use correct slot_size page
    int index = size_to_index(slot_size); // Use that slot size to find the index of the correct page in the free_pages list

    page_header *page = free_pages[index]; // Get the address of the page of correct slot size
    // Iterate through pages of that slot size until an available slot is found
    while (page != NULL && page->num_free == 0) {
        page = page->next;
    }

    // If the page of that slot size is not initialized yet, or all the pages of that slot size are full
    if (page == NULL) {
        page = init_page(slot_size); // Initialize a new page of that slot size
        if (page == NULL) {
            pthread_mutex_unlock(&lock);
            return NULL;
        }
        page->next = free_pages[index]; // Push back the full page in the list (new page->next = full page)
        free_pages[index] = page; // Change the page in free_pages to the new page that has open slots
    }

    uint16_t offset = page->free_list; // Store the offset (will be offset of first open slot) from the free_list (page address + offset will equal address of the open slot)
    void *slot = (char *)page + offset; // Store the address of the open slot that this allocation will use
    page->free_list = *(uint16_t *)slot; // Change out the address stored in free_list to the offset stored in the used slot (will be the address of the next slot when concatenated)
    page->num_free--; // Decrement the amount of available slots in the page

    pthread_mutex_unlock(&lock); // Allocation done, give up the lock
    return slot; // Return the address of the allocated slot
}

/*
DESCRIPTION: Shared library version of calloc
PARAMETERS: nmemb - number of elements to allocate
            size - size of of an individual element
RETURNS: ptr - pointer to the start of usable memory of the slot that this allocation will use
*/
void *calloc(size_t nmemb, size_t size) {
    if (nmemb == 0 || size == 0) return NULL;
    size_t total = nmemb * size; // Calculate total amount of memory needed
    void *ptr = malloc(total); // Indirection, just use malloc logic to find a free slot for the allocation
    if (ptr != NULL) memset(ptr, 0, total); // Zero out the allocated memory as required by calloc
    return ptr;
}

/*
DESCRIPTION: Shared library version of realloc
PARAMETERS: ptr - address to the existing allocation
            size - size of new allocation needed
RETURNS: new_ptr - address of the start of usable memory for the new allocation
*/
void *realloc(void *ptr, size_t size) {
    if (ptr == NULL) return malloc(size); // If no existing allocation exists, just malloc
    // If wanting to realloc to size 0, just free existing allocation
    if (size == 0) {
        free(ptr);
        return NULL;
    }

    page_header *page = page_finder(ptr); // Use page_finder to find the address of the start of the page (start of page_header)
    size_t old_size;

    if (page->slot_size == 0) { // Check if allocation was a large allocation
        large_header *h = (large_header *)((char *)ptr - sizeof(large_header));
        old_size = h->size - sizeof(large_header);
    } else {
        old_size = page->slot_size; // Store old size slot
    }

    void *new_ptr = malloc(size); // Indirection, use malloc to allocate new chunk
    if (new_ptr == NULL) return NULL;

    size_t copy_size;
    if (old_size < size) {
        copy_size = old_size;
    } else copy_size = size;

    memcpy(new_ptr, ptr, copy_size); // Copy data from original allocation into new allocation
    free(ptr); // Free old allocation
    return new_ptr;
}

/*
DESCRIPTION: Shared library version of free
PARAMETERS: ptr - address of start of chunk of memory to be freed
RETURNS: void
*/
void free(void *ptr) {
    if (ptr == NULL) return;

    pthread_mutex_lock(&lock); // Ensure atomicity

    page_header *page = page_finder(ptr); // Find the page that the address lives in

    if (page->slot_size == 0) { // Determine if memory to be freed was a large allocation
        free_large(ptr); // Use free_large to unmap whole chunk
        pthread_mutex_unlock(&lock);
        return;
    }

    uint16_t offset = (uint16_t)((char *)ptr - (char *)page); // Calculate the slot that the memory is in
    *(uint16_t *)ptr = page->free_list; // Store the offset of the next currently free slot in the slot getting freed
    page->free_list = offset; // Store the offset of the slot getting freed in the free_list so it gets reused
    page->num_free++; // Incrememnt the amount of slots available

    pthread_mutex_unlock(&lock); // Give up lock
}