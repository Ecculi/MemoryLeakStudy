// ShallowFree1.c
//
// WHAT THIS SHOWS:
//   A struct whose fields point to their OWN heap allocations.
//   A) Deep free: every inner allocation is freed first, then the struct itself.
//   B) Shallow free: only the struct is freed -> the inner allocations LEAK.
//
// KEY RULE: C has no destructors. Every malloc needs its own free, and inner
//           allocations must be freed BEFORE the struct that points to them.
//           Standard pattern: a create/destroy function pair for each struct.
//
// Manual run: on Terminal window:
// cd /workspaces/MemoryLeakStudy/C
// gcc -Wall -Wextra -g -fsanitize=address,undefined ShallowFree1.c -o ShallowFree1 && ./ShallowFree1

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Person {
    char *name;            // points to its own heap block
    int  *scores;          // points to its own heap block
    int   scoreCount;
};

// Allocates 3 heap blocks: the struct, the name and the scores.
struct Person *person_create(const char *name, int scoreCount)
{
    struct Person *p = malloc(sizeof *p);                  // block 1: the struct
    if (p == NULL)
        return NULL;

    p->name = malloc(strlen(name) + 1);                    // block 2: the name (+1 for '\0')
    p->scores = malloc(scoreCount * sizeof *p->scores);    // block 3: the scores
    if (p->name == NULL || p->scores == NULL) {
        free(p->name);                                     // free(NULL) is allowed and does nothing
        free(p->scores);
        free(p);
        return NULL;
    }

    strcpy(p->name, name);
    for (int i = 0; i < scoreCount; ++i)
        p->scores[i] = 0;
    p->scoreCount = scoreCount;
    return p;
}

// Frees all 3 blocks: inside first, the struct last.
void person_destroy(struct Person *p)
{
    if (p == NULL)
        return;
    free(p->name);         // 1) inner blocks first, while p is still valid
    free(p->scores);
    free(p);               // 2) the struct last: after this, p->name can no longer be read
}

void deepFree(void)                 // version A: no leak
{
    struct Person *pera = person_create("Pera", 10);
    if (pera == NULL)
        return;
    printf("A: created %s with %d scores\n", pera->name, pera->scoreCount);

    person_destroy(pera);          // frees name, scores and the struct
    printf("A: person_destroy() freed all 3 blocks\n");
}

void shallowFree(void)              // version B: leaks
{
    struct Person *masa = person_create("Masa", 10);
    if (masa == NULL)
        return;
    printf("B: created %s with %d scores\n", masa->name, masa->scoreCount);

    free(masa);                     // frees ONLY the struct: the pointers to name and
                                    // scores were inside it, so they are gone now -> LEAK
    printf("B: free(masa) freed 1 block, 2 blocks leaked\n");
}

int main(void)
{
    // Flush output after every line, so nothing is lost if LeakSanitizer ends the program.
    setvbuf(stdout, NULL, _IOLBF, 0);

    printf("--- A ---\n");
    deepFree();

    printf("\n--- B ---\n");
    shallowFree();

    return 0;
}


// This code will print (addresses and PIDs will vary):
/*
--- A ---
A: created Pera with 10 scores
A: person_destroy() freed all 3 blocks

--- B ---
B: created Masa with 10 scores
B: free(masa) freed 1 block, 2 blocks leaked

=================================================================
==22610==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 40 byte(s) in 1 object(s) allocated from:
    #0 0x7ed5c4104808 in __interceptor_malloc ../../../../src/libsanitizer/asan/asan_malloc_linux.cc:144
    #1 0x5a028b6e5449 in person_create /workspaces/MemoryLeakStudy/C/ShallowFree1.c:34
    #2 0x5a028b6e5adb in shallowFree /workspaces/MemoryLeakStudy/C/ShallowFree1.c:72
    #3 0x5a028b6e5c5b in main /workspaces/MemoryLeakStudy/C/ShallowFree1.c:91
    #4 0x7ed5c34bc082 in __libc_start_main ../csu/libc-start.c:308

Direct leak of 5 byte(s) in 1 object(s) allocated from:
    #0 0x7ed5c4104808 in __interceptor_malloc ../../../../src/libsanitizer/asan/asan_malloc_linux.cc:144
    #1 0x5a028b6e53e8 in person_create /workspaces/MemoryLeakStudy/C/ShallowFree1.c:33
    #2 0x5a028b6e5adb in shallowFree /workspaces/MemoryLeakStudy/C/ShallowFree1.c:72
    #3 0x5a028b6e5c5b in main /workspaces/MemoryLeakStudy/C/ShallowFree1.c:91
    #4 0x7ed5c34bc082 in __libc_start_main ../csu/libc-start.c:308

SUMMARY: AddressSanitizer: 45 byte(s) leaked in 2 allocation(s).
*/

// HOW TO READ THE REPORT:
// - Both leaks are "Direct", not "Indirect": the only pointers to them were inside
//   the struct, and the struct itself was freed. Nothing leaked points to them.
//   (Compare CircularReference1.cpp, where leaked blocks point to each other -> "Indirect".)
// - The struct (block 1) is NOT in the report: free(masa) freed it correctly.
// - The report points to person_create(), where the memory was allocated,
//   not to shallowFree(), where the mistake (the missing frees) actually is.
//
// C++ COMPARISON:
//   With std::string name and std::vector<int> scores, the compiler-generated
//   destructor would free both automatically. person_destroy() is C's manual
//   version of a destructor.