#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <sys/syscall.h> // Required for the syscall() function

// =====================================================================================
//  Section: Safe Helper Functions (to avoid recursive interceptions)
// =====================================================================================

/**
 * @brief A simple, safe integer-to-string converter for logging.
 *
 * @param num The number to convert.
 * @param buffer The character buffer to write the string into.
 */
void safe_itoa(size_t num, char* buffer)
{
    if (num == 0)
    {
        buffer[0] = '0';
        buffer[1] = '\0';
        return;
    }

    int i = 0;
    size_t n = num;
    while (n > 0)
    {
        buffer[i++] = (n % 10) + '0';
        n = n / 10;
    }
    buffer[i] = '\0';

    // Reverse the generated string
    int j = 0;
    char temp;
    for (j = 0; j < i / 2; j++)
    {
        temp = buffer[j];
        buffer[j] = buffer[i - 1 - j];
        buffer[i - 1 - j] = temp;
    }
}

/**
 * @brief A safe pointer-address-to-hex-string converter.
 *
 * @param ptr The pointer whose address will be converted.
 * @param buffer The character buffer to write the string into.
 */
void safe_ptr_to_hex(void* ptr, char* buffer)
{
    // Implementation is the same as the previous version...
    unsigned long addr = (unsigned long)ptr;
    const char* hex_chars = "0123456789abcdef";
    if (addr == 0) { strcpy(buffer, "NULL"); return; }
    strcpy(buffer, "0x");
    int i = sizeof(addr) * 2 - 1;
    for (int j = 2; j < sizeof(addr) * 2 + 2; ++j) {
        buffer[j] = hex_chars[(addr >> (i * 4)) & 0xF];
        i--;
    }
    buffer[sizeof(addr) * 2 + 2] = '\0';
}


/**
 * @brief A safe logging function using the low-level write() syscall.
 *
 * @param message The string message to write to standard output.
 */
void safe_log(const char *message)
{
    // syscall(SYS_write, file_descriptor, buffer, count)
    syscall(SYS_write, STDOUT_FILENO, message, strlen(message));
}


// =====================================================================================
//  Section: Pointers to Real Library Functions
// =====================================================================================

static void* (*real_malloc)(size_t) = NULL;
static void (*real_free)(void*) = NULL;
static int (*real_open)(const char*, int, ...) = NULL;
static int (*real_close)(int) = NULL;
static ssize_t (*real_write)(int, const void*, size_t) = NULL;


// =====================================================================================
//  Section: Library Constructor
// =====================================================================================

/**
 * @brief This constructor is run automatically by the dynamic linker when the
 * library is loaded. It resolves the addresses of the real functions.
 */
__attribute__((constructor))
void initialize(void)
{
    real_malloc = dlsym(RTLD_NEXT, "malloc");
    real_free = dlsym(RTLD_NEXT, "free");
    real_open = dlsym(RTLD_NEXT, "open");
    real_close = dlsym(RTLD_NEXT, "close");
    real_write = dlsym(RTLD_NEXT, "write");
}


// =====================================================================================
//  Section: Interceptor Function Implementations
// =====================================================================================

void* malloc(size_t size)
{
    void* ptr = real_malloc(size); // Call the real function first

    char log_buffer[128];
    char size_str[20];
    char ptr_str[20];

    // Safely build the log message string
    safe_itoa(size, size_str);
    safe_ptr_to_hex(ptr, ptr_str);
    strcpy(log_buffer, "--> malloc(");
    strcat(log_buffer, size_str);
    strcat(log_buffer, ") = ");
    strcat(log_buffer, ptr_str);
    strcat(log_buffer, "\n");
    safe_log(log_buffer);
    
    return ptr;
}

void free(void* ptr)
{
    char log_buffer[128];
    char ptr_str[20];
    
    // Build the log message before calling the real free
    safe_ptr_to_hex(ptr, ptr_str);
    strcpy(log_buffer, "--> free(");
    strcat(log_buffer, ptr_str);
    strcat(log_buffer, ")\n");
    safe_log(log_buffer);
    
    real_free(ptr); // Call the real function
}

int open(const char* pathname, int flags, ...)
{
    // We only care about the first two arguments for logging purposes
    int fd = real_open(pathname, flags);

    char log_buffer[256];
    char fd_str[10];

    safe_itoa(fd, fd_str);
    strcpy(log_buffer, "--> open(path=\"");
    strcat(log_buffer, pathname);
    strcat(log_buffer, "\") = ");
    strcat(log_buffer, fd_str);
    strcat(log_buffer, "\n");
    safe_log(log_buffer);

    return fd;
}

int close(int fd)
{
    int result = real_close(fd);

    char log_buffer[64];
    char fd_str[10];
    
    safe_itoa(fd, fd_str);
    strcpy(log_buffer, "--> close(fd=");
    strcat(log_buffer, fd_str);
    strcat(log_buffer, ")\n");
    safe_log(log_buffer);

    return result;
}

ssize_t write(int fd, const void* buf, size_t count)
{
    ssize_t bytes_written = real_write(fd, buf, count);

    char log_buffer[128];
    char fd_str[10];
    char count_str[20];
    char written_str[20];

    safe_itoa(fd, fd_str);
    safe_itoa(count, count_str);
    safe_itoa(bytes_written, written_str);

    strcpy(log_buffer, "--> write(fd=");
    strcat(log_buffer, fd_str);
    strcat(log_buffer, ", count=");
    strcat(log_buffer, count_str);
    strcat(log_buffer, ") = ");
    strcat(log_buffer, written_str);
    strcat(log_buffer, "\n");
    safe_log(log_buffer);

    return bytes_written;
}