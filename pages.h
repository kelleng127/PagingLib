/* 
FILE: pages.h
DESCRIPTION: Header file for page header structs and page helper functions
Kellen Grossenbacher
CPSC 3220
2026 March 25
Project 3
*/

#ifndef PAGES_H
#define PAGES_H

#include <stddef.h>
#include <stdint.h>
#include <sys/mman.h>
#include <string.h>
#include <pthread.h>
#include <stdio.h>

#define PAGESIZE 4096
#define NUM_SIZE_CLASSES 10 // Anything between 1 and 2^10 will use regular malloc
#define LARGE_THRESHOLD 1024 // Size threshold to use large_malloc

typedef struct page_header {
    int slot_size; // Size of frames in that page
    int num_slots; // Number of frames in that page (based on slot size)
    int num_free; // Number of unused frames left in page
    uint16_t free_list; // 2 bytes to store the offset portion (hence the uint16) that is concatenated with page address to get address of next free frame in page
    struct page_header *next; // Stores the address of the next page of same slot size
} page_header;

typedef struct large_header {
    size_t size; // Stores the total size of the allocation to make free_large easy
    int slot_size; // Used as a flag, always set to 0 (no slots just one big chunk) so that free_large can be called instead of regular free
} large_header;

extern page_header *free_pages[NUM_SIZE_CLASSES]; // Declare free pages list (start with 1 of each size)
extern pthread_mutex_t lock; // Declare lock to be used for atomic allocation

size_t size_classifier(size_t size);
int size_to_index(int slot_size);
page_header *page_finder(void *ptr);

page_header *init_page(int slot_size);

void *malloc_large(size_t size);
void free_large(void *ptr);

#endif
