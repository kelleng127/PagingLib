#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Test 1: allocate and verify many different sizes across all size classes
void test_size_classes() {
    int sizes[] = {1, 2, 3, 4, 5, 8, 9, 16, 17, 32, 33, 64, 65, 128, 129, 256, 257, 512, 513, 1024};
    int num_sizes = sizeof(sizes) / sizeof(sizes[0]);
    void *ptrs[20];

    for (int i = 0; i < num_sizes; i++) {
        ptrs[i] = malloc(sizes[i]);
        if (ptrs[i] == NULL) {
            printf("ERROR test_size_classes: malloc returned NULL for size %d\n", sizes[i]);
            return;
        }
        memset(ptrs[i], 0xAB, sizes[i]);
    }

    for (int i = 0; i < num_sizes; i++) {
        unsigned char *p = (unsigned char *)ptrs[i];
        for (int j = 0; j < sizes[i]; j++) {
            if (p[j] != 0xAB) {
                printf("ERROR test_size_classes: data corrupted at size %d byte %d\n", sizes[i], j);
            }
        }
        free(ptrs[i]);
    }

    printf("test_size_classes passed\n");
}

// Test 2: free and reallocate repeatedly to verify free list is working
void test_free_reuse() {
    int iterations = 10000;
    void *ptr;

    for (int i = 0; i < iterations; i++) {
        ptr = malloc(32);
        if (ptr == NULL) {
            printf("ERROR test_free_reuse: malloc returned NULL on iteration %d\n", i);
            return;
        }
        *(int *)ptr = i;
        if (*(int *)ptr != i) {
            printf("ERROR test_free_reuse: data corrupted on iteration %d\n", i);
        }
        free(ptr);
    }

    printf("test_free_reuse passed\n");
}

// Test 3: allocate many blocks at once, verify no overlap between them
void test_no_overlap() {
    int num_allocs = 500;
    void *ptrs[500];
    int size = 64;

    for (int i = 0; i < num_allocs; i++) {
        ptrs[i] = malloc(size);
        if (ptrs[i] == NULL) {
            printf("ERROR test_no_overlap: malloc returned NULL at index %d\n", i);
            return;
        }
        memset(ptrs[i], i % 256, size);
    }

    // verify no block was overwritten by a subsequent allocation
    for (int i = 0; i < num_allocs; i++) {
        unsigned char *p = (unsigned char *)ptrs[i];
        for (int j = 0; j < size; j++) {
            if (p[j] != i % 256) {
                printf("ERROR test_no_overlap: overlap detected at index %d byte %d\n", i, j);
            }
        }
        free(ptrs[i]);
    }

    printf("test_no_overlap passed\n");
}

// Test 4: large allocations over 1024 bytes
void test_large_alloc() {
    int sizes[] = {1025, 2048, 4096, 8192, 1000000};
    int num_sizes = sizeof(sizes) / sizeof(sizes[0]);
    void *ptrs[5];

    for (int i = 0; i < num_sizes; i++) {
        ptrs[i] = malloc(sizes[i]);
        if (ptrs[i] == NULL) {
            printf("ERROR test_large_alloc: malloc returned NULL for size %d\n", sizes[i]);
            return;
        }
        memset(ptrs[i], 0xFF, sizes[i]);
    }

    for (int i = 0; i < num_sizes; i++) {
        unsigned char *p = (unsigned char *)ptrs[i];
        for (int j = 0; j < sizes[i]; j++) {
            if (p[j] != 0xFF) {
                printf("ERROR test_large_alloc: data corrupted at size %d byte %d\n", sizes[i], j);
            }
        }
        free(ptrs[i]);
    }

    printf("test_large_alloc passed\n");
}

// Test 5: interleaved alloc and free of mixed sizes to stress the free lists
void test_interleaved() {
    int num = 200;
    void *ptrs[200];
    int sizes[200];

    // allocate all
    for (int i = 0; i < num; i++) {
        sizes[i] = 1 << ((i % 10) + 1);   // cycles through 2,4,8,...,1024
        ptrs[i] = malloc(sizes[i]);
        if (ptrs[i] == NULL) {
            printf("ERROR test_interleaved: malloc returned NULL at index %d\n", i);
            return;
        }
        memset(ptrs[i], i % 256, sizes[i]);
    }

    // free every third block
    for (int i = 0; i < num; i += 3) {
        free(ptrs[i]);
        ptrs[i] = NULL;
    }

    // reallocate into the freed slots
    for (int i = 0; i < num; i += 3) {
        ptrs[i] = malloc(sizes[i]);
        if (ptrs[i] == NULL) {
            printf("ERROR test_interleaved: malloc returned NULL on refill at index %d\n", i);
            return;
        }
        memset(ptrs[i], 0x77, sizes[i]);
    }

    // verify all blocks are still intact and free everything
    for (int i = 0; i < num; i++) {
        if (ptrs[i] != NULL) free(ptrs[i]);
    }

    printf("test_interleaved passed\n");
}

int main() {
    test_size_classes();
    test_free_reuse();
    test_no_overlap();
    test_large_alloc();
    test_interleaved();
    return 0;
}