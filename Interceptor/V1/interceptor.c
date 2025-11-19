#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdlib.h>
#include <unistd.h> // Required for the write() system call
#include <string.h> // Required for strlen()

// Static function pointer for the real malloc
static void* (*real_malloc)(size_t) = NULL;

// A safe logging function that uses the write() syscall
void safe_log(const char *message) {
    write(STDOUT_FILENO, message, strlen(message));
}

/*
 * Constructor to initialize the function pointer.
 */
__attribute__((constructor))
void initialize(void) {
    real_malloc = dlsym(RTLD_NEXT, "malloc");
}

/*
 * The working malloc interceptor with safe logging.
 */
void* malloc(size_t size) {
    if (real_malloc == NULL) {
        safe_log("ERROR: Malloc interceptor not initialized!\n");
        return NULL;
    }

    // Use our safe logging function instead of printf
    safe_log("--> Intercepted a call to malloc()\n");
    
    // Call the real malloc and return the result directly.
    return real_malloc(size);
}