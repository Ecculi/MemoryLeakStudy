
// ErrorPathLeak1.c
//
// WHAT THIS SHOWS:
//   A function acquires 3 resources in a row: a buffer, an open file and a second buffer.
//   Any step can fail, and on failure everything acquired SO FAR must be released.
//   A) One cleanup section at the end, every error jumps there with 'goto cleanup'.
//      Releasing is written once, so no error path can forget anything.
//   B) Every error path does its own cleanup and returns early.
//      The cleanup is repeated in each branch, and one branch forgets free(input) -> LEAK.
//
// KEY RULE: in C, give a function ONE exit path that releases everything
//           ('goto cleanup'). This is C's replacement for C++ destructors / RAII.
//
// Manual run: on Terminal window:
// cd /workspaces/MemoryLeakStudy/C
// gcc -Wall -Wextra -g -fsanitize=address,undefined ErrorPathLeak1.c -o ErrorPathLeak1 && ./ErrorPathLeak1
 
#include <stdio.h>
#include <stdlib.h>
 
// malloc and fopen almost never fail in a test run, so failures are simulated:
// 'failAt' makes step 1, 2 or 3 behave as if it failed (0 = no failure).
// A simulated failure gives NULL INSTEAD of allocating, exactly like a real failure:
//     (failAt == 3) ? NULL : malloc(200)   ->   if failAt is 3, malloc is not called at all
 
int processWithCleanup(int failAt)          // version A: no leak
{
    int result = -1;                         // assume failure until everything succeeds
    char *input  = NULL;                     // all resources start as "not acquired",
    FILE *log    = NULL;                     // so the cleanup section can always tell
    char *output = NULL;                     // what needs to be released
 
    input = (failAt == 1) ? NULL : malloc(100);            // step 1
    if (input == NULL)
        goto cleanup;
 
    log = (failAt == 2) ? NULL : fopen("/dev/null", "w");  // step 2
    if (log == NULL)
        goto cleanup;
 
    output = (failAt == 3) ? NULL : malloc(200);           // step 3
    if (output == NULL) {
        printf("A: step 3 failed -> jumping to cleanup\n");
        goto cleanup;
    }
 
    fprintf(log, "all resources acquired\n");   // the actual work would be here
    result = 0;
 
cleanup:                                     // the ONLY place where resources are released,
    free(output);                            // in reverse order of acquisition
    if (log != NULL)
        fclose(log);                         // free(NULL) is allowed, fclose(NULL) is not
    free(input);
    return result;
}
 
int processWithEarlyReturns(int failAt)      // version B: leaks
{
    char *input = (failAt == 1) ? NULL : malloc(100);      // step 1
    if (input == NULL)
        return -1;                           // nothing acquired yet
 
    FILE *log = (failAt == 2) ? NULL : fopen("/dev/null", "w");   // step 2
    if (log == NULL) {
        free(input);                         // correct: releases step 1
        return -1;
    }
 
    char *output = (failAt == 3) ? NULL : malloc(200);     // step 3
    if (output == NULL) {
        printf("B: step 3 failed -> returning early\n");
        fclose(log);                         // releases step 2...
        return -1;                           // ...but FORGETS free(input) -> 100 bytes leak
    }
 
    fprintf(log, "all resources acquired\n");
 
    free(output);
    fclose(log);
    free(input);
    return 0;
}
 
int main(void)
{
    // Flush output after every line, so nothing is lost if LeakSanitizer ends the program.
    setvbuf(stdout, NULL, _IOLBF, 0);
 
    printf("--- A ---\n");
    printf("A: result = %d\n", processWithCleanup(3));
 
    printf("\n--- B ---\n");
    printf("B: result = %d\n", processWithEarlyReturns(3));
 
    return 0;
}


// This code will print (addresses and PIDs will vary):
/*
--- A ---
A: step 3 failed -> jumping to cleanup
A: result = -1

--- B ---
B: step 3 failed -> returning early
B: result = -1

=================================================================
==21267==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 100 byte(s) in 1 object(s) allocated from:
    #0 0x7d2a6b153808 in __interceptor_malloc ../../../../src/libsanitizer/asan/asan_malloc_linux.cc:144
    #1 0x5af102503423 in processWithEarlyReturns /workspaces/MemoryLeakStudy/C/ErrorPathLeak1.c:61
    #2 0x5af1025035a5 in main /workspaces/MemoryLeakStudy/C/ErrorPathLeak1.c:95
    #3 0x7d2a6a50b082 in __libc_start_main ../csu/libc-start.c:308

SUMMARY: AddressSanitizer: 100 byte(s) leaked in 1 allocation(s).
*/

// NOTES:
// - Every failAt value (0-3) was tested for both versions: A never leaks,
//   B leaks only when step 3 fails. Bugs like this hide in error paths that
//   normal test runs never take.
// - The report points to step 1 (where 'input' was allocated), but the bug is in
//   the step 3 error branch. Ask: "which exit path did not release this?"
// - A forgotten fclose() would NOT show up as a leak: the C library keeps every
//   open FILE in its own internal list, so the FILE is still reachable.
//   Valgrind shows it only as "still reachable" (472 bytes, with --show-leak-kinds=all),
//   and LeakSanitizer not at all. That is why this example forgets free(input) instead.
// - 'goto cleanup' is the standard pattern in C code such as the Linux kernel.
//   The C++ version of the same problem was solved with RAII in ExceptionLeak1.cpp.