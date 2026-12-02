
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char name[20];
    int offset;
    int size;
} Variable;

// Calculate variable address
void* calculateAddress(void* baseAddress, int offset) {
    return (char*)baseAddress + offset;
}

int main() {

    // Allocate memory for the stack frame
    int stackSize = 100;

    char *stack = (char*)malloc(stackSize);

    if (stack == NULL) {
        printf("Memory allocation failed!\n");
        return 1;
    }

    // Define variables and their offsets
    Variable variables[] = {
        {"a", 0, sizeof(int)},
        {"b", 4, sizeof(int)},
        {"c", 8, sizeof(int)}
    };

    int n = 3;

    printf("Base address: %p\n\n", (void*)stack);

    printf("Variable\tOffset\tAddress\n");

    for (int i = 0; i < n; i++) {

        void* address = calculateAddress(
            stack,
            variables[i].offset
        );

        printf("%s\t\t%d\t%p\n",
               variables[i].name,
               variables[i].offset,
               address);
    }

    // Release allocated memory
    free(stack);

    return 0;
}
