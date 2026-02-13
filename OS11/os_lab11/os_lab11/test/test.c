#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
//mmap and munmap library:
#include <sys/mman.h>

// 1 Gigabyte
#define ALLOC_SIZE (1024 * 1024 * 1024) 

int main() {
    char *mem;

    printf("PID: %d\n", getpid());
    
    // --- STEP 1: Initial State ---
    printf("1. Program started. Check RAM usage (top/htop).\n");
    printf("   Press Enter to allocate 1GB virtual memory...");
    getchar();

    // Allocate 1GB using mmap (Anonymous - Not linked to any file)

    /* TODO1: use mmap() with these arguments:
    prot: read and write, 
    flag: Private and anonymous,
    fd: never mind! (usually use -1 for anonymous),
    offset: 0 */ 

    mem = mmap(
        NULL,                 
        ALLOC_SIZE,         
        PROT_READ | PROT_WRITE, 
        MAP_PRIVATE | MAP_ANONYMOUS, 
        -1,                   
        0                   
    );

    if (mem == MAP_FAILED) {
        perror("mmap failed");
        exit(1);
    }

    // --- STEP 2: Allocation Done (Virtual Only) ---
    printf("\n2. 1GB Allocated via mmap! \n");
    printf("    Check '/proc/%d/maps': You will see a huge block.\n", getpid());
    printf("    Check top command: Look at VIRT vs RES columns.\n");

    printf("   (Notice: RES is still small, VIRT is huge).\n");
    printf("    Press Enter to actually TOUCH (write to) the memory...");
    getchar();

    // --- STEP 3: Touching the Memory (Physical Allocation) ---
    // We write to every page (4KB) to force the OS to give us real RAM frames.
    int page_size = 4096;
    for (size_t i = 0; i < ALLOC_SIZE; i += page_size) {
        mem[i] = 'A'; // This causes a Page Fault -> OS allocates physical frame
    }

    printf("\n3. Memory Touched! \n");
    printf("   Check 'top' command again. Now RES should be ~1GB.\n");
    printf("   Press Enter to exit and free memory...");
    getchar();
    
    // Cleanup
    // TODO 2:  munmap(addr, size) systemcall 
    munmap(mem, ALLOC_SIZE);

    return 0;
}

