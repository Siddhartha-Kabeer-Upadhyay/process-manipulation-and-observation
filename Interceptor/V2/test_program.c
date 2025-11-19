#include <stdio.h>
#include <stdlib.h>

int main() {
    puts("Attempting to allocate 10 bytes...");
    
    // Allocate some memory. This call will be intercepted.
    void* mem = malloc(10);
    
    if (mem) {
        puts("Memory allocated successfully by test_program.");
        free(mem); // Clean up the memory.
    } else {
        puts("Memory allocation failed.");
    }
    
    return 0;
}