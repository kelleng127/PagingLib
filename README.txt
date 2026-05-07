Author: Kellen Grossenbacher
Course: CPSC 3220
Date: March 25, 2026
Project: Project 3


Description:

A segregated free list allocator implemented as a shared library. Small
allocations (<=1024 bytes) are rounded up to the nearest power of two
and given a slot in a premapped 4k page, each page holding slots of a single
size class. Large allocations (>1024 bytes) get their own dedicated mmap
chunk with a header storing the allocation size for use on free. Pages
are never unmapped for small allocations. Thread safety is handled with
a single global mutex.

DESIGN:

Files:
- allocator.c/h: Implements malloc, calloc, realloc, and free
- pages.c/h: Page management, helper functions, and data structures
- Makefile: Builds libmyalloc.so from allocator.c and pages.c


REFERENCES:
https://man7.org/linux/man-pages/man2/mmap.2.html
https://man7.org/linux/man-pages/man2/munmap.2.html
https://man7.org/linux/man-pages/man7/pthreads.7.html
https://users.ece.utexas.edu/~adnan/gdb-refcard.pdf


KNOWN PROBLEMS:

1. Orignially I was using void pointers to store the addresses of the next slots in both the free_list and inside the memory slots themselves (segregated free list). However 
I ran into issues with the smaller slot size pages because the slots could not hold the pointers let alone additional data. Thus I switched to use uint16_t (2 byte) offsets that only 
store the offset within the page (just had to concatenate with page address to get full address of slot). This allowed me to store the next slot pointers the same way in all of 
the different sized pages.

2. I am currently not meeting the extra credit threshold for speed. I think this is due to the linear search I use for finding pages with available slots. I'm sure there
is a more efficient way to do this, and likely the cause of my slow performance.
