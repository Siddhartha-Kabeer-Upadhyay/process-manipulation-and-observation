#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

// --- A simple, safe integer-to-string converter ---
// It writes the string backwards into a buffer and then reverses it.
void safe_itoa(size_t num, char* buffer) {
    if (num == 0) {
        buffer[0] = '0';
        buffer[1] = '\0';
        return;
    }

    int i = 0;
    size_t n = num;
    while (n > 0) {
        buffer[i++] = (n % 10) + '0';
        n = n / 10;
    }
    buffer[i] = '\0';

    // Reverse the string
    int j = 0;
    char temp;
    for (j = 0; j < i / 2; j++) {
        temp = buffer[j];
        buffer[j] = buffer[i - 1 - j];
        buffer[i - 1 - j] = temp;
    }
}


static void* (*real_malloc)(size_t) = NULL;

void safe_log(const char *message) {
    write(STDOUT_FILENO, message, strlen(message));
}

__attribute__((constructor))
void initialize(void) {
    real_malloc = dlsym(RTLD_NEXT, "malloc");
}

void* malloc(size_t size) {
    if (real_malloc == NULL) {
        safe_log("ERROR: Malloc interceptor not initialized!\n");
        return NULL;
    }
    
    // Buffer to hold the log message and the number
    char log_buffer[100];
    char size_str[20];

    // Build and print the log message safely
    safe_itoa(size, size_str);
    strcpy(log_buffer, "--> Intercepted malloc(size=");
    strcat(log_buffer, size_str);
    strcat(log_buffer, ")\n");
    safe_log(log_buffer);
    
    return real_malloc(size);
}