#ifndef MALLOC_H
#define MALLOC_H

#include <stddef.h>

void* my_malloc(size_t size);
void my_free(void* ptr);
void* my_realloc(void* ptr, size_t size);
void print_leaks();
void print_heap_state();
void print_heap_state();
#endif
