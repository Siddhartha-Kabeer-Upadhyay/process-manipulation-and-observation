#include <stdio.h>
#include <stdlib.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/reg.h> // Required for register constants like ORIG_RAX
#include <sys/user.h>

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <program> [args]\n", argv[0]);
        return 1;
    }

    pid_t child_pid = fork();

    if (child_pid == 0) {
        // --- Child ---
        ptrace(PTRACE_TRACEME, 0, NULL, NULL);
        kill(getpid(), SIGSTOP);
        execv(argv[1], &argv[1]);
        perror("execv failed");
        exit(1);
    }

    // --- Controller ---
    waitpid(child_pid, NULL, 0); // Wait for SIGSTOP
    ptrace(PTRACE_SETOPTIONS, child_pid, 0, PTRACE_O_TRACESYSGOOD);

    // Resume past the execv() setup
    ptrace(PTRACE_SYSCALL, child_pid, NULL, NULL); waitpid(child_pid, NULL, 0);
    ptrace(PTRACE_SYSCALL, child_pid, NULL, NULL); waitpid(child_pid, NULL, 0);

    printf("Controller: Child running '%s'. Tracing syscalls...\n", argv[1]);
    
    while (1) {
        ptrace(PTRACE_SYSCALL, child_pid, NULL, NULL);
        int status;
        waitpid(child_pid, &status, 0);

        if (WIFEXITED(status)) break;

        // On x86-64, ORIG_RAX holds the syscall number
        struct user_regs_struct regs;
        ptrace(PTRACE_GETREGS, child_pid, NULL, &regs);
        printf("SYSCALL Intercepted: %lld\n", regs.orig_rax);

        // Step over the syscall execution (exit stop)
        ptrace(PTRACE_SYSCALL, child_pid, NULL, NULL);
        waitpid(child_pid, &status, 0);
    }

    printf("Controller: Tracing complete.\n");
    return 0;
}