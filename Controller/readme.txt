Version 1: The Simple Attacher
Features: This was the proof-of-concept. It takes a PID, attaches to an existing running process, pauses it, and then detaches. It proves you can control another process. 
Command: sudo ./controller_v1 <PID_OF_TARGET>

Version 2: Launch & Trace (Raw Numbers)
Features: This version introduced fork() and execv(). Instead of attaching to a random process, it launches its own target (like ls). It intercepts every system call and prints the raw syscall number (e.g., 59, 1, 257). 
Command: ./controller_v2 /bin/ls

Version 3: The Decoder (Names & Arguments)
Features: This version added the syscall_names array to translate numbers into human-readable names. Crucially, it added the read_string_from_target function to read memory from the child process, allowing us to see filenames for openat calls. 
Command: ./controller_v3 /bin/ls

Version 4: The Hijacker (Active Control)
Features: This version introduced active manipulation. It detects a specific filename ("test.txt") and intervenes. It catches the exit of the system call and modifies the RAX register (the return value) to -1, tricking the target program into thinking the operation failed. 
Command: ./controller_v4 /bin/cat test.txt


Version 5: The Master Controller (Advanced Features)
Features: This is the culmination of everything. It includes:
ANSI Colors: For a professional dashboard look.
Latency Monitor: Measures execution time of every syscall.
Network Sniffer: Decodes IP addresses from connect calls.
The Hijack: Includes the return-value hijack logic. 
Command: ./controller_v5 /bin/cat test.txt OR ./controller_master wget google.com

Version 6: The Injection
Features: The "Shell Spawn" Injection:
Trigger: It watches for the getpid system call (syscall 39). This is a harmless call often used by programs.
Action: When it sees getpid, it pauses, writes the "spawn shell" machine code over the current instruction pointer, and resumes.
Result: The target program vanishes and is replaced by a new command shell (/bin/sh).
Command: ./controller_v6 ./v6_victim