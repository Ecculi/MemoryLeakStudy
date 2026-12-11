// MemoryRegions1.c
//
// WHAT THIS SHOWS:
//   Where variables live in memory, and how long they live.
//     static  (.data, .bss, .rodata): globals, static variables, string literals.
//             Lives for the whole program run.
//     stack:  local variables. Each function call gets its own stack frame,
//             which is removed when the function returns.
//     heap:   malloc'd memory. Lives until free() is called.
//   1) Addresses of variables in each region
//   2) static vs. stack variable inside a function
//   3) Stack growth direction (recursion)
//
// KEY POINT: only the heap needs manual freeing -> every memory leak is a heap leak.
//
// Manual run: on Terminal window:
// cd /workspaces/MemoryLeakStudy/C
// gcc -Wall -Wextra -g -fsanitize=address,undefined MemoryRegions1.c -o MemoryRegions1 && ./MemoryRegions1

#include <stdio.h>
#include <stdlib.h>

// AddressSanitizer may move local variables to a separate "fake stack" (to detect
// use of a returned function's locals). That would hide the real stack layout in
// part 3, so this example turns the feature off. Only used with -fsanitize=address.
const char* __asan_default_options(void) { return "detect_stack_use_after_return=0"; }

int initializedGlobal = 1;          // static region (.data): initialized global
int uninitializedGlobal;            // static region (.bss): set to 0 automatically
static int fileLocal = 2;           // static region (.data): visible in this file only

void counter(void)
{
    static int calls = 0;           // static region: keeps its value between calls
    int local = 0;                  // stack: created again on every call
    calls++;
    local++;
    printf("  counter(): calls=%d, local=%d\n", calls, local);
}

// noinline + work after the recursive call: keeps the optimizer (-O2) from merging
// the calls into one frame, so every level really gets its own stack frame.
__attribute__((noinline)) void depth(int level)
{
    int x = level;                  // every call has its own x in its own stack frame
    printf("  level %d: &x = %p\n", x, (void *)&x);
    if (level < 3)
        depth(level + 1);
    printf("  level %d: returning, its frame is removed\n", x);
}

int main(void)
{
    // Flush output after every line, so nothing is lost if the program is stopped.
    setvbuf(stdout, NULL, _IOLBF, 0);

    int onStack = 3;                            // stack
    int *onHeap = malloc(sizeof *onHeap);       // the pointer is on the stack, the int is on the heap
    const char *literal = "hello";              // the characters are in .rodata (read-only)
    if (onHeap == NULL)
        return 1;
    *onHeap = 4;

    printf("1) Addresses:\n");
    printf("  code       main                %p\n", (void *)main);
    printf("  .rodata    literal             %p\n", (void *)literal);
    printf("  .data      initializedGlobal   %p\n", (void *)&initializedGlobal);
    printf("  .data      fileLocal           %p\n", (void *)&fileLocal);
    printf("  .bss       uninitializedGlobal %p\n", (void *)&uninitializedGlobal);
    printf("  heap       *onHeap             %p\n", (void *)onHeap);
    printf("  stack      onStack             %p\n", (void *)&onStack);

    printf("\n2) static vs. stack inside a function:\n");
    counter();
    counter();
    counter();

    printf("\n3) Stack growth direction (recursion):\n");
    depth(1);

    free(onHeap);                   // heap: freeing is the programmer's job
    return 0;
}


// This code will print (addresses vary on every run because of ASLR,
// but the ORDER of the regions stays the same):
/*
1) Addresses:
  code       main                0x592bc3cfc585
  .rodata    literal             0x592bc3cfd1e0
  .data      initializedGlobal   0x592bc3cff020
  .data      fileLocal           0x592bc3cff060
  .bss       uninitializedGlobal 0x592bc3d00144
  heap       *onHeap             0x602000000010
  stack      onStack             0x7fff3c8aafb0

2) static vs. stack inside a function:
  counter(): calls=1, local=1
  counter(): calls=2, local=1
  counter(): calls=3, local=1

3) Stack growth direction (recursion):
  level 1: &x = 0x7fff3c8aaf00
  level 2: &x = 0x7fff3c8aae50
  level 3: &x = 0x7fff3c8aada0
  level 3: returning, its frame is removed
  level 2: returning, its frame is removed
  level 1: returning, its frame is removed
*/

// NOTES:
// - The distance between the levels depends on the build: about 0x30 bytes with -O0,
//   0x20 with -O2, and 0xA0 with ASan, which adds guard areas (redzones) around locals.
// - The stack growth direction is a property of the CPU architecture and ABI;
//   the C standard does not define it.
// - 'static' has two meanings in C:
//     inside a function   -> changes the LIFETIME (counter's 'calls' survives between calls)
//     at file level       -> changes the VISIBILITY (fileLocal is visible in this file only)