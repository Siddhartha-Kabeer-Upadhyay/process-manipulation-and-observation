#include <stdio.h>
#include <unistd.h>

int main() 
{
    printf("I am a normal program.\n");
    printf("I am about to call getpid()...\n");
    getpid(); 
    printf("This line will NEVER run because I am now a shell.\n");
    return 0;
}
