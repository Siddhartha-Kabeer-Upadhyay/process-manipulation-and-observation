#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int main() 
{
    printf("Starting file I/O test...\n");

    int fd = open("testfile.txt", O_WRONLY | O_CREAT, 0644); // Open a file for writing. Create it if it doesn't exist.
    if (fd == -1) 
	{
        perror("open");
        return 1;
    }

    char* text = "Hello, Interceptor!"; // Write a string to the file.
    write(fd, text, 18);

    close(fd); // Close the file.
    
    printf("File I/O test finished.\n");
    return 0;
}