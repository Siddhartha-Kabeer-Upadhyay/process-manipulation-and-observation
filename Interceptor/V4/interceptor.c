/**
 * =====================================================================================
 *
 * Filename:  interceptor.c
 *
 * Description:  A multi-purpose tracer using LD_PRELOAD to intercept and log
 * memory allocation and file I/O function calls. This tool is
 * designed for educational and diagnostic purposes.
 *
 * =====================================================================================
 */

#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <stdarg.h>
#include <sys/syscall.h>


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
    syscall(SYS_write, STDOUT_FILENO, message, strlen(message));
}


// =====================================================================================
//  Section: Pointers to Real Library Functions
// =====================================================================================

// A flag to indicate the program is in the process of shutting down.
static int is_exiting = 0;

static void* (*real_malloc)(size_t) = NULL;
static void (*real_free)(void*) = NULL;
static int (*real_open)(const char*, int, ...) = NULL;
static int (*real_close)(int) = NULL;
static ssize_t (*real_write)(int, const void*, size_t) = NULL;
static void (*real_exit)(int) = NULL;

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
    if(!real_malloc) 
	{ 
		safe_log("Error in dlsym for malloc\n"); 
	}
    real_free = dlsym(RTLD_NEXT, "free");
    if(!real_free) 
	{ 
		safe_log("Error in dlsym for free\n"); 
	}
    real_open = dlsym(RTLD_NEXT, "open");
    if(!real_open) 
	{ 
		safe_log("Error in dlsym for open\n"); 
	}
    real_close = dlsym(RTLD_NEXT, "close");
    if(!real_close) 
	{ 
		safe_log("Error in dlsym for close\n"); 
	}
    real_write = dlsym(RTLD_NEXT, "write");
    if(!real_write) 
	{ 
		safe_log("Error in dlsym for write\n"); 
	}
    real_exit = dlsym(RTLD_NEXT, "exit");
    if(!real_exit) 
	{ 
		safe_log("Error in dlsym for exit\n"); 
	}
}

void exit(int status) __attribute__((noreturn));
// =====================================================================================
//  Section: Interceptor Function Implementations
// =====================================================================================

// NEW: The interceptor for the exit() function.
void __attribute__((noreturn)) exit(int status)
{
    if (!real_exit) { for(;;); }
    is_exiting = 1;
    safe_log("--> exit() called. Interceptor logging is now disabled.\n");
    real_exit(status);
    while(1);
}

void* malloc(size_t size)
{
    if (!real_malloc) { safe_log("FATAL: real_malloc not resolved\n"); return NULL; }
    if (is_exiting)
    {
        return real_malloc(size);
    }
    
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
    if (!real_free) { safe_log("FATAL: real_free not resolved\n"); return; }
    if (is_exiting)
    {
        real_free(ptr);
        return;
    }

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
    if (!real_open) { safe_log("FATAL: real_open not resolved\n"); return -1; }
    int mode = 0;
    if (flags & O_CREAT)
    {
        va_list args;
        va_start(args, flags);
        mode = va_arg(args, int);
        va_end(args);
    }    
    if (is_exiting)
    {
        return real_open(pathname, flags, mode);
    }    

    // We only care about the first three arguments for logging purposes
    int fd = real_open(pathname, flags, mode);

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
    if (!real_close) { safe_log("FATAL: real_close not resolved\n"); return -1; }
    if (is_exiting)
    {
        return real_close(fd);
    }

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
    if (!real_write) { safe_log("FATAL: real_write not resolved\n"); return -1; }
    if (is_exiting)
    {
        return real_write(fd, buf, count);
    }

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