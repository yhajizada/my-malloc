#include <stdio.h>
#include <string.h>
#include "../src/malloc.h"

int main() {
    printf("Realloc test\n");

    char *str = my_malloc(10);
    strcpy(str, "Hello");
    printf("First: %s\n", str);

    str = my_realloc(str, 50);
    strcat(str, " World");
    printf("Final: %s\n", str);

    my_free(str);
    print_leaks();
    print_heap_state();
    return 0;
}
