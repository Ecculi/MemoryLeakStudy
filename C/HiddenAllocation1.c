// HiddenAllocation1.c
//
// WHAT THIS SHOWS:
//   Some library functions allocate heap memory FOR you and hand you the pointer.
//   There is no malloc in your own code, but you still own the memory and must free it.
//     strdup(s)                     -> returns a malloc'd copy of s
//     getline(&line, &size, file)   -> mallocs (and reallocs) the line buffer
//   A) The caller frees what the library allocated.
//   B) The caller does not notice the hidden allocations -> both LEAK.
//
// KEY RULE: read the documentation of every function that returns a pointer
//           (or fills one in): who owns the memory, and how is it released?
//           ("man 3 strdup": "Memory for the new string is obtained with malloc(3),
//            and can be freed with free(3).")
//
// Manual run: on Terminal window:
// cd /workspaces/MemoryLeakStudy/C
// gcc -Wall -Wextra -g -fsanitize=address,undefined HiddenAllocation1.c -o HiddenAllocation1 && ./HiddenAllocation1

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char CONFIG_TEXT[] = "speed=100\nmode=auto\n";   // pretend this is a config file

void freesHiddenAllocations(void)        // version A: no leak
{
    char *name = strdup("sensor-A");     // hidden malloc inside strdup
    if (name == NULL)
        return;
    printf("A: name = %s\n", name);

    // fmemopen lets us read a string as if it were a file (no real file needed)
    FILE *config = fmemopen((void *)CONFIG_TEXT, strlen(CONFIG_TEXT), "r");
    if (config == NULL) {
        free(name);
        return;
    }

    char  *line = NULL;                  // NULL + 0: getline allocates the buffer itself
    size_t size = 0;
    while (getline(&line, &size, config) != -1)     // hidden malloc/realloc inside getline
        printf("A: line = %s", line);

    free(line);                          // the buffer belongs to us, even though getline made it
    fclose(config);
    free(name);                          // strdup's copy belongs to us too
}

void forgetsHiddenAllocations(void)      // version B: leaks
{
    char *name = strdup("sensor-B");     // looks like a plain assignment, but allocates
    if (name == NULL)
        return;
    printf("B: name = %s\n", name);

    FILE *config = fmemopen((void *)CONFIG_TEXT, strlen(CONFIG_TEXT), "r");
    if (config == NULL)
        return;                          // (also leaks name on this path)

    char  *line = NULL;
    size_t size = 0;
    while (getline(&line, &size, config) != -1)
        printf("B: line = %s", line);

    fclose(config);                      // the file is closed...
}                                        // ...but 'line' and 'name' are never freed -> 2 LEAKS

int main(void)
{
    // Flush output after every line, so nothing is lost if LeakSanitizer ends the program.
    setvbuf(stdout, NULL, _IOLBF, 0);

    printf("--- A ---\n");
    freesHiddenAllocations();

    printf("\n--- B ---\n");
    forgetsHiddenAllocations();

    return 0;
}


// This code will print (addresses and PIDs will vary):
/*
--- A ---
A: name = sensor-A
A: line = speed=100
A: line = mode=auto

--- B ---
B: name = sensor-B
B: line = speed=100
B: line = mode=auto
==5669== 
==5669== HEAP SUMMARY:
==5669==     in use at exit: 129 bytes in 2 blocks
==5669==   total heap usage: 11 allocs, 9 frees, 18,306 bytes allocated
==5669== 
==5669== 9 bytes in 1 blocks are definitely lost in loss record 1 of 2
==5669==    at 0x483B7F3: malloc (in /usr/lib/x86_64-linux-gnu/valgrind/vgpreload_memcheck-amd64-linux.so)
==5669==    by 0x48F338E: strdup (strdup.c:42)
==5669==    by 0x1093E9: forgetsHiddenAllocations (HiddenAllocation1.c:52)
==5669==    by 0x10919E: main (HiddenAllocation1.c:78)
==5669== 
==5669== 120 bytes in 1 blocks are definitely lost in loss record 2 of 2
==5669==    at 0x483B7F3: malloc (in /usr/lib/x86_64-linux-gnu/valgrind/vgpreload_memcheck-amd64-linux.so)
==5669==    by 0x48D7543: getdelim (iogetdelim.c:62)
==5669==    by 0x109471: forgetsHiddenAllocations (HiddenAllocation1.c:63)
==5669==    by 0x10919E: main (HiddenAllocation1.c:78)
==5669== 
==5669== LEAK SUMMARY:
==5669==    definitely lost: 129 bytes in 2 blocks
==5669==    indirectly lost: 0 bytes in 0 blocks
==5669==      possibly lost: 0 bytes in 0 blocks
==5669==    still reachable: 0 bytes in 0 blocks
==5669==         suppressed: 0 bytes in 0 blocks
==5669== 
==5669== For lists of detected and suppressed errors, rerun with: -s
==5669== ERROR SUMMARY: 2 errors from 2 contexts (suppressed: 0 from 0)
*/

// HOW TO READ THE REPORT:
// - The top frames are inside the C library (getdelim, strdup), not in your code.
//   Skip down to the FIRST frame in your own file: that is the call that allocated.
//   (Valgrind shows the same: "by 0x...: strdup (strdup.c:42)" then your line.)
// - 120 bytes is the size of getline's first buffer in glibc. This is an
//   implementation detail: another C library may choose a different size.
//
// NOTES:
// - strdup and getline are POSIX functions (strdup is also standard C since C23).
//   Their man pages say the caller must free the result. Other common examples:
//   realpath(path, NULL), getcwd(NULL, 0), asprintf, scandir.
// - A forgotten fclose() would not be reported as a leak (see ErrorPathLeak1.c):
//   the C library keeps open FILEs in its own list, so they stay "still reachable".