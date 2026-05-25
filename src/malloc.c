#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include "malloc.h"

typedef struct block_meta {
    size_t size;
    int free;
    struct block_meta *next;
    struct block_meta *prev;
    int magic;
} block_meta;

#define META_SIZE sizeof(block_meta)
#define MAGIC 0x12345678

static block_meta *global_base = NULL;

block_meta *find_free_block(block_meta **last, size_t size) {
    block_meta *current = global_base;
    while (current && !(current->free && current->size >= size)) {
        *last = current;
        current = current->next;
    }
    return current;
}

block_meta *request_space(block_meta* last, size_t size) {
    block_meta *block;
    block = sbrk(0); 
    void *request = sbrk(size + META_SIZE);
    if (request == (void*) -1) {
        return NULL;
    }

    if (last) { 
        last->next = block;
    }

    block->size = size;
    block->next = NULL;
    block->prev = last;
    block->free = 0;
    block->magic = MAGIC;
    return block;
}

void split_block(block_meta* block, size_t size) {
    if (block->size >= size + META_SIZE + 16) {
        block_meta* new_block = (block_meta*)((char*)(block + 1) + size);
        new_block->size = block->size - size - META_SIZE;
        new_block->free = 1;
        new_block->magic = MAGIC;
        new_block->next = block->next;
        new_block->prev = block;
        
        if (block->next) {
            block->next->prev = new_block;
        }
        
        block->size = size;
        block->next = new_block;
    }
}

void merge_blocks(block_meta* block) {
    if (block->next && block->next->free) {
        block->size += META_SIZE + block->next->size;
        block->next = block->next->next;
        if (block->next) {
            block->next->prev = block;
        }
    }

    if (block->prev && block->prev->free) {
        block->prev->size += META_SIZE + block->size;
        block->prev->next = block->next;
        if (block->next) {
            block->next->prev = block->prev;
        }
    }
}

void* my_malloc(size_t size) {
    block_meta *block;

    if (size <= 0) {
        return NULL;
    }

    if (!global_base) {
        block = request_space(NULL, size);
        if (!block) return NULL;
        global_base = block;
    } else {
        block_meta *last = global_base;
        block = find_free_block(&last, size);
        if (!block) {
            block = request_space(last, size);
            if (!block) return NULL;
        } else {
            block->free = 0;
            block->magic = MAGIC;
            split_block(block, size);
        }
    }

    return (block + 1);
}

void my_free(void* ptr) {
    if (!ptr) return;

    block_meta* block_ptr = (block_meta*)ptr - 1;

    if (block_ptr->magic != MAGIC) {
        printf("Invalid free\n");
        return;
    }

    block_ptr->free = 1;
    block_ptr->magic = 0;
    merge_blocks(block_ptr);
}

void print_leaks() {
    block_meta* current = global_base;
    int leak_count = 0;
    size_t total_leaked = 0;

    printf("\n=== MEMORY LEAK REPORT ===\n");
    while (current) {
        if (!current->free && current->magic == MAGIC) {
            printf("LEAK: %zu bytes at %p\n", current->size, (void*)(current + 1));
            leak_count++;
            total_leaked += current->size;
        }
        current = current->next;
    }

    if (leak_count == 0) {
        printf("No leaks detected\n");
    } else {
        printf("Total: %d leaks, %zu bytes\n", leak_count, total_leaked);
    }
    printf("==========================\n");
}

void print_heap_state() {
    block_meta* current = global_base;
    int i = 0;
    printf("\n=== HEAP STATE ===\n");
    while (current) {
        printf("Block %d: size=%zu, free=%d, addr=%p\n", 
               i, current->size, current->free, (void*)(current + 1));
        current = current->next;
        i++;
    }
    printf("==================\n");
}

void* my_realloc(void* ptr, size_t size) {
    if (!ptr) {
        return my_malloc(size);
    }

    if (size == 0) {
        my_free(ptr);
        return NULL;
    }

    block_meta* block_ptr = (block_meta*)ptr - 1;

    if (block_ptr->magic != MAGIC) {
        printf("Invalid realloc\n");
        return NULL;
    }

    if (block_ptr->size >= size) {
        split_block(block_ptr, size);
        return ptr;
    }

    void* new_ptr = my_malloc(size);
    if (!new_ptr) {
        return NULL;
    }

    memcpy(new_ptr, ptr, block_ptr->size);
    my_free(ptr);
    return new_ptr;
}
