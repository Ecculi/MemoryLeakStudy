// ReturnLocalPointer1.c
//
// WHAT THIS SHOWS:
//   A function gives its caller a pointer to one of its OWN local variables.
//   The local lives in the function's stack frame, and that frame is removed when
//   the function returns -> the caller is left with a dangling pointer into the stack.
//   A) Safe: the CALLER owns the buffer and passes it in. The function only fills it.
//   B) Broken: the function stores the address of its local buffer in '*out'.
//      The text looks fine at first, but the next function call reuses the same
//      stack memory and overwrites it.
//
// This is not a leak but the opposite: memory is released TOO EARLY.
// It is the stack version of a heap use-after-free (compare LinkedListFree1.c).
//
// KEY RULE: never let a pointer to a local variable outlive the function.
//           Let the caller provide the memory, or allocate it on the heap
//           (then the caller must free it).
//
// Order: A runs first, because B can crash the program.
//
// Manual run: on Terminal window:
// cd /workspaces/MemoryLeakStudy/C
// gcc -Wall -Wextra -g -fsanitize=address,undefined ReturnLocalPointer1.c -o ReturnLocalPointer1 && ./ReturnLocalPointer1

#include <stdio.h>
#include <string.h>

// AddressSanitizer finds use of a returned function's locals only when this check is on.
// (Only used when compiled with -fsanitize=address; otherwise it is just an unused function.)
const char* __asan_default_options(void) { return "detect_stack_use_after_return=1"; }

void makeGreetingSafe(const char *name, char *out, size_t size)    // version A: safe
{
    snprintf(out, size, "Hello, %s!", name);   // writes into the CALLER's buffer
}

void makeGreetingBroken(const char *name, const char **out)        // version B: dangling
{
    char buffer[32];                           // lives in THIS function's stack frame
    snprintf(buffer, sizeof buffer, "Hello, %s!", name);
    *out = buffer;                             // the caller gets the address of 'buffer'...
}                                              // ...and the frame (with 'buffer') is removed here

// Any ordinary function call: it uses the same stack area that makeGreeting just left.
__attribute__((noinline)) void otherWork(void)
{
    volatile char scratch[64];                 // volatile: the compiler must really write it
    memset((char *)scratch, 'X', sizeof scratch);
}

int main(void)
{
    // Flush output after every line, so nothing is lost if the program is stopped.
    setvbuf(stdout, NULL, _IOLBF, 0);

    printf("--- A ---\n");
    char greetingA[32];                        // main's own buffer: lives until main returns
    makeGreetingSafe("Pera", greetingA, sizeof greetingA);
    printf("A: before other call: %s\n", greetingA);
    otherWork();
    printf("A: after other call:  %s\n", greetingA);

    printf("\n--- B ---\n");
    const char *greetingB = NULL;
    makeGreetingBroken("Masa", &greetingB);
    printf("B: before other call: %s\n", greetingB);   // already invalid, may still look right
    otherWork();
    printf("B: after other call:  %s\n", greetingB);   // the stack memory has been reused

    return 0;
}


// This code will print (addresses and PIDs will vary):
/*
1) Debug build with AddressSanitizer (the ▷ button):

--- A ---
A: before other call: Hello, Pera!
A: after other call:  Hello, Pera!

--- B ---
=================================================================
==33770==ERROR: AddressSanitizer: stack-use-after-return on address 0x76daa8e00120 at pc 0x76daad388dcb bp 0x7ffe3916b1e0 sp 0x7ffe3916a958
READ of size 13 at 0x76daa8e00120 thread T0
    #0 0x76daad388dca in printf_common ../../../../src/libsanitizer/sanitizer_common/sanitizer_common_interceptors_format.inc:546
    #1 0x76daad389dec in __interceptor_vprintf ../../../../src/libsanitizer/sanitizer_common/sanitizer_common_interceptors.inc:1600
    #2 0x76daad389ee6 in __interceptor_printf ../../../../src/libsanitizer/sanitizer_common/sanitizer_common_interceptors.inc:1658
    #3 0x5fc7f31ce79e in main /workspaces/MemoryLeakStudy/C/ReturnLocalPointer1.c:66
    #4 0x76daac7b1082 in __libc_start_main ../csu/libc-start.c:308
    #5 0x5fc7f31ce22d in _start (/workspaces/MemoryLeakStudy/C/ReturnLocalPointer1+0x222d)

Address 0x76daa8e00120 is located in stack of thread T0 at offset 32 in frame
    #0 0x5fc7f31ce347 in makeGreetingBroken /workspaces/MemoryLeakStudy/C/ReturnLocalPointer1.c:38

  This frame has 1 object(s):
    [32, 64) 'buffer' (line 39) <== Memory access at offset 32 is inside this variable
HINT: this may be a false positive if your program uses some custom stack unwind mechanism, swapcontext or vfork
      (longjmp and C++ exceptions *are* supported)
SUMMARY: AddressSanitizer: stack-use-after-return ../../../../src/libsanitizer/sanitizer_common/sanitizer_common_interceptors_format.inc:546 in printf_common
Shadow bytes around the buggy address:
  0x0edbd51b7fd0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x0edbd51b7fe0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x0edbd51b7ff0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x0edbd51b8000: f1 f1 f1 f1 00 f2 f2 f2 00 00 00 00 f3 f3 f3 f3
  0x0edbd51b8010: f5 f5 f5 f5 f5 f5 f5 f5 f5 f5 f5 f5 f5 f5 f5 f5
=>0x0edbd51b8020: f5 f5 f5 f5[f5]f5 f5 f5 f5 f5 f5 f5 00 00 00 00
  0x0edbd51b8030: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x0edbd51b8040: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x0edbd51b8050: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x0edbd51b8060: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x0edbd51b8070: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
Shadow byte legend (one shadow byte represents 8 application bytes):
  Addressable:           00
  Partially addressable: 01 02 03 04 05 06 07 
  Heap left redzone:       fa
  Freed heap region:       fd
  Stack left redzone:      f1
  Stack mid redzone:       f2
  Stack right redzone:     f3
  Stack after return:      f5
  Stack use after scope:   f8
  Global redzone:          f9
  Global init order:       f6
  Poisoned by user:        f7
  Container overflow:      fc
  Array cookie:            ac
  Intra object redzone:    bb
  ASan internal:           fe
  Left alloca redzone:     ca
  Right alloca redzone:    cb
  Shadow gap:              cc
==33770==ABORTING
*/


/*
2) Release build -O0 (gcc -O0 -g), without any tool:

--- B ---
B: before other call: Hello, Masa!                           <- looks fine: nothing has reused the memory yet
B: after other call:  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX...    <- otherWork() wrote over the old frame


3) Release build -O2 (gcc -O2 -g), without any tool:

--- B ---
B: before other call: Hello, Masa!
B: after other call:  Hello, Masa!                           <- the bug is there, but invisible

   The optimizer laid out the frames differently, so otherWork() happened not to touch
   the old buffer. The program is still wrong: any change elsewhere can break it.
*/

// NOTES:
// - Valgrind reports this differently: after a function returns, Valgrind marks the
//   old stack area as undefined, so reading it gives
//   "Conditional jump or move depends on uninitialised value(s)" inside printf/strlen,
//   pointing to main's printf line. It is not reported as an "Invalid read".
// - GCC 12+ warns about storing the address of a local in '*out'
//   (-Wdangling-pointer, enabled by -Wall). The Codespace's GCC 9 does not.
// - Returning the address directly ('return buffer;') is easier for the compiler to see:
//   GCC warns (-Wreturn-local-addr) and even makes the function return NULL on purpose.
//   That is why this example passes the address out through a parameter instead.