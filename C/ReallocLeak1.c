// ReallocLeak1.c
//
// WHAT THIS SHOWS:
//   realloc() resizes a heap block. On success it may move the block to a new
//   address (always use the returned pointer). If it FAILS, it returns NULL and leaves the
//   original block untouched and still allocated.
//   A) Safe pattern: store the result in a temporary pointer first.
//      On failure the original pointer is still valid and can be freed.
//   B) Leaking pattern: p = realloc(p, size);
//      On failure p is overwritten with NULL -> the only pointer to the
//      original block is lost -> LEAK (and the data in it is lost too).
//
// KEY RULE: never assign realloc's result directly back to the only pointer
//           you have to the block.
//
// Manual run: on Terminal window:
// cd /workspaces/MemoryLeakStudy/C
// gcc -Wall -Wextra -g -fsanitize=address,undefined ReallocLeak1.c -o ReallocLeak1 && ./ReallocLeak1

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// AddressSanitizer normally ABORTS the program when an allocation is impossibly
// large. This tells it to behave like the normal C library instead: return NULL.
// (Only used when compiled with -fsanitize=address; otherwise it is just an unused function.)
const char* __asan_default_options(void) { return "allocator_may_return_null=1"; }

// Far too big to ever succeed -> forces realloc() to fail so the error path runs.
#define HUGE_SIZE (SIZE_MAX / 2)

void safeRealloc(void)              // version A: no leak
{
    char *buffer = malloc(16);      // 16 bytes on the heap
    if (buffer == NULL)
        return;
    strcpy(buffer, "important data");

    char *tmp = realloc(buffer, HUGE_SIZE);   // result goes to a TEMPORARY pointer
    if (tmp == NULL) {
        // realloc failed, but 'buffer' still points to the original block
        printf("A: realloc failed, buffer still valid: \"%s\"\n", buffer);
        free(buffer);                          // so it can still be freed
        return;
    }
    buffer = tmp;                              // only on success: take the new pointer
    free(buffer);
}

void leakingRealloc(void)           // version B: leaks
{
    char *buffer = malloc(16);      // 16 bytes on the heap
    if (buffer == NULL)
    
        return;
    strcpy(buffer, "important data");

    buffer = realloc(buffer, HUGE_SIZE);      // result overwrites the ONLY pointer
    if (buffer == NULL) {
        // realloc failed and 'buffer' is now NULL: the original 16 bytes are
        // still allocated, but nothing points to them anymore -> LEAK
        printf("B: realloc failed, buffer is NULL, original block is lost\n");
        return;                                // free(NULL) would do nothing anyway
    }
    free(buffer);
}

int main(void)
{
    // Flush output after every line. Without this, printf output can be lost when
    // stdout goes to a pipe/file: LeakSanitizer ends the program before the buffer is written.
    setvbuf(stdout, NULL, _IOLBF, 0);

    printf("--- A ---\n");
    safeRealloc();

    printf("\n--- B ---\n");
    leakingRealloc();

    return 0;
}


// This code will print (addresses and PIDs will vary):
/*
--- A ---
==1234==WARNING: AddressSanitizer failed to allocate 0x7fffffffffffffff bytes   <- expected: HUGE_SIZE
A: realloc failed, buffer still valid: "important data"

--- B ---
==1234==WARNING: AddressSanitizer failed to allocate 0x7fffffffffffffff bytes
B: realloc failed, buffer is NULL, original block is lost

=================================================================
==1234==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 16 byte(s) in 1 object(s) allocated from:      <- the original block from B
    #0 ... in malloc
    #1 ... in leakingRealloc .../ReallocLeak1.c:52              <- char *buffer = malloc(16);
    #2 ... in main .../ReallocLeak1.c:77

SUMMARY: AddressSanitizer: 16 byte(s) leaked in 1 allocation(s).
*/

// NOTES:
// - In real programs realloc rarely fails, which is exactly why this bug survives
//   testing: the leaking line works perfectly until the day memory runs low.
// - The same "temporary pointer" rule applies to any function that returns a new
//   pointer OR NULL on failure while leaving the old resource alive.