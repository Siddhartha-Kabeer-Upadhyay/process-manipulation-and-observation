To compile the .so file:
`` gcc -shared -fPIC -o interceptor.so interceptor.c -ldl ``

To run it with another c program or a linux command:

`` LD_PRELOAD=./interceptor.so <program name or command> ``
