/* 
FILE: allocator.h
DESCRIPTION: Header file for memory management functions to be reimplemented to avoid implicit definition warnings
Kellen Grossenbacher
CPSC 3220
2026 March 25
Project 3
*/

#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>

void *malloc(size_t size);
void *calloc(size_t nmemb, size_t size);
void *realloc(void *ptr, size_t size);
void free(void *ptr);

#endif