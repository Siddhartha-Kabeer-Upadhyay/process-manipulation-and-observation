#include <stdio.h>
#include <stdlib.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <PID>\n", argv[0]);
        return 1;
    }

    pid_t target_pid = atoi(argv[1]);

    printf("Attempting to attach to PID %d...\n", target_pid);

    // Attach to the target process
    if (ptrace(PTRACE_ATTACH, target_pid, NULL, NULL) == -1)
    {
        perror("ptrace attach failed");
        return 1;
    }

    printf("Successfully attached. Waiting for process to stop...\n");
    
    // Wait for the process to stop (it gets a SIGSTOP signal)
    waitpid(target_pid, NULL, 0);
    
    printf("Process stopped. Now detaching...\n");

    // Detach from the target process and let it continue
    if (ptrace(PTRACE_DETACH, target_pid, NULL, NULL) == -1)
    {
        perror("ptrace detach failed");
        return 1;
    }

    printf("Detached successfully. Target process is resuming.\n");
    return 0;
}