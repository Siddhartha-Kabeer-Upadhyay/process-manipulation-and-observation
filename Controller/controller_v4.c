#include <stdio.h>
#include <stdlib.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/user.h>
#include <string.h>
#include <errno.h>

void read_string_from_target(pid_t child_pid, unsigned long address, char* buffer, size_t size) {
    size_t bytes_read = 0;
    while (bytes_read < size - 1) {
        unsigned long aligned_addr = (address + bytes_read) - ((address + bytes_read) % sizeof(long));
        errno = 0;
        long data = ptrace(PTRACE_PEEKDATA, child_pid, aligned_addr, NULL);
        if (errno != 0) { buffer[bytes_read] = '\0'; return; }

        char* bytes = (char*)&data;
        for (size_t i = (address + bytes_read) % sizeof(long); i < sizeof(long); ++i) {
            if (bytes[i] == '\0') { buffer[bytes_read] = '\0'; return; }
            if (bytes_read < size - 1) buffer[bytes_read++] = bytes[i];
        }
    }
    buffer[size - 1] = '\0';
}

int main(int argc, char *argv[]) {
    if (argc < 2) return 1;
    pid_t child_pid = fork();
    if (child_pid == 0) {
        ptrace(PTRACE_TRACEME, 0, NULL, NULL);
        kill(getpid(), SIGSTOP);
        execv(argv[1], &argv[1]);
        exit(1);
    }

    waitpid(child_pid, NULL, 0);
    ptrace(PTRACE_SETOPTIONS, child_pid, 0, PTRACE_O_TRACESYSGOOD);
    ptrace(PTRACE_SYSCALL, child_pid, NULL, NULL); waitpid(child_pid, NULL, 0);
    ptrace(PTRACE_SYSCALL, child_pid, NULL, NULL); waitpid(child_pid, NULL, 0);

    int hijack_pending = 0;

    while (1) {
        ptrace(PTRACE_SYSCALL, child_pid, NULL, NULL);
        int status;
        waitpid(child_pid, &status, 0);
        if (WIFEXITED(status)) break;

        struct user_regs_struct regs;
        ptrace(PTRACE_GETREGS, child_pid, NULL, &regs);

        if (hijack_pending) {
            // --- SYSCALL EXIT (Hijack Execution) ---
            printf("--> [HIJACK] Intercepted exit. Injecting Error (-1)...\n");
            regs.rax = -1; 
            ptrace(PTRACE_SETREGS, child_pid, NULL, &regs);
            hijack_pending = 0;
        } else {
            // --- SYSCALL ENTRY (Hijack Detection) ---
            if (regs.orig_rax == 257) { // openat
                char filename[256];
                read_string_from_target(child_pid, regs.rsi, filename, 256);
                printf("SYSCALL: openat('%s')\n", filename);

                if (strcmp(filename, "test.txt") == 0) {
                    printf("--> [HIJACK] Target Detected! Arming trap...\n");
                    hijack_pending = 1;
                }
            }
        }
    }
    return 0;
}