
// LinkedListFree1.c
//
// WHAT THIS SHOWS:
//   Freeing a singly linked list node by node.
//   A) Correct: read node->next BEFORE freeing the node.
//   B) Broken: the for loop frees the node in its body and THEN reads node->next
//      in its third part -> reading freed memory (use-after-free).
//      What happens next depends on the C library: garbage pointer, double free
//      detected, segmentation fault... or nothing visible at all.
//
// KEY RULE: after free(p), the memory belongs to the allocator again.
//           Read everything you still need from it BEFORE calling free.
//
// Order: A runs first, because B can crash the program.
//
// Manual run: on Terminal window:
// cd /workspaces/MemoryLeakStudy/C
// gcc -Wall -Wextra -g -fsanitize=address,undefined LinkedListFree1.c -o LinkedListFree1 && ./LinkedListFree1
 
#include <stdio.h>
#include <stdlib.h>
 
struct Node {
    int          value;
    struct Node *next;
};
 
// Adds a new node to the front of the list and returns the new head.
struct Node *list_push_front(struct Node *head, int value)
{
    struct Node *node = malloc(sizeof *node);
    if (node == NULL)
        return head;
    node->value = value;
    node->next  = head;
    return node;
}
 
struct Node *list_create(int count)
{
    struct Node *list = NULL;
    for (int i = 1; i <= count; ++i)
        list = list_push_front(list, i * 10);
    return list;
}
 
void list_print(const struct Node *head)
{
    for (const struct Node *node = head; node != NULL; node = node->next)
        printf("%d -> ", node->value);
    printf("NULL\n");
}
 
void list_free_correct(struct Node *head)       // version A: correct
{
    struct Node *node = head;
    while (node != NULL) {
        struct Node *next = node->next;         // 1) save the next pointer while node is still valid
        free(node);                             // 2) only then free the node
        node = next;                            // 3) continue with the saved pointer
    }
}
 
void list_free_broken(struct Node *head)        // version B: use-after-free
{
    // for loop order: body first (free), THEN the third part (node = node->next),
    // so node->next is read from memory that was just freed.
    for (struct Node *node = head; node != NULL; node = node->next)
        free(node);
}
 
int main(void)
{
    // Flush output after every line, so nothing is lost if the program is stopped.
    setvbuf(stdout, NULL, _IOLBF, 0);
 
    printf("--- A ---\n");
    struct Node *listA = list_create(5);
    list_print(listA);
    list_free_correct(listA);
    listA = NULL;
    printf("A: list freed\n");
 
    printf("\n--- B ---\n");
    struct Node *listB = list_create(5);
    list_print(listB);
    list_free_broken(listB);
    listB = NULL;
    printf("B: list freed\n");                  // may never be reached
 
    return 0;
}
 
// This code will print (addresses and PIDs will vary):
/*
--- A ---
50 -> 40 -> 30 -> 20 -> 10 -> NULL
A: list freed

--- B ---
50 -> 40 -> 30 -> 20 -> 10 -> NULL
=================================================================
==13771==ERROR: AddressSanitizer: heap-use-after-free on address 0x602000000138 at pc 0x5ebb68710749 bp 0x7ffd43591520 sp 0x7ffd43591510
READ of size 8 at 0x602000000138 thread T0
    #0 0x5ebb68710748 in list_free_broken /workspaces/MemoryLeakStudy/C/LinkedListFree1.c:69
    #1 0x5ebb68710829 in main /workspaces/MemoryLeakStudy/C/LinkedListFree1.c:88
    #2 0x798763225082 in __libc_start_main ../csu/libc-start.c:308
    #3 0x5ebb6871028d in _start (/workspaces/MemoryLeakStudy/C/LinkedListFree1+0x228d)

0x602000000138 is located 8 bytes inside of 16-byte region [0x602000000130,0x602000000140)
freed by thread T0 here:
    #0 0x798763e6d40f in __interceptor_free ../../../../src/libsanitizer/asan/asan_malloc_linux.cc:122
    #1 0x5ebb687106dd in list_free_broken /workspaces/MemoryLeakStudy/C/LinkedListFree1.c:70
    #2 0x5ebb68710829 in main /workspaces/MemoryLeakStudy/C/LinkedListFree1.c:88
    #3 0x798763225082 in __libc_start_main ../csu/libc-start.c:308

previously allocated by thread T0 here:
    #0 0x798763e6d808 in __interceptor_malloc ../../../../src/libsanitizer/asan/asan_malloc_linux.cc:144
    #1 0x5ebb68710365 in list_push_front /workspaces/MemoryLeakStudy/C/LinkedListFree1.c:32
    #2 0x5ebb687104a5 in list_create /workspaces/MemoryLeakStudy/C/LinkedListFree1.c:44
    #3 0x5ebb6871080d in main /workspaces/MemoryLeakStudy/C/LinkedListFree1.c:86
    #4 0x798763225082 in __libc_start_main ../csu/libc-start.c:308

SUMMARY: AddressSanitizer: heap-use-after-free /workspaces/MemoryLeakStudy/C/LinkedListFree1.c:69 in list_free_broken
Shadow bytes around the buggy address:
  0x0c047fff7fd0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x0c047fff7fe0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x0c047fff7ff0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x0c047fff8000: fa fa fd fd fa fa fd fd fa fa fd fd fa fa fd fd
  0x0c047fff8010: fa fa fd fd fa fa 00 00 fa fa 00 00 fa fa 00 00
=>0x0c047fff8020: fa fa 00 00 fa fa fd[fd]fa fa fa fa fa fa fa fa
  0x0c047fff8030: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
  0x0c047fff8040: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
  0x0c047fff8050: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
  0x0c047fff8060: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
  0x0c047fff8070: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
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
==13771==ABORTING
*/


// HOW THE BUG WAS FOUND FROM A CORE DUMP ONLY (no Valgrind, no debug run):
// 1) gdb ./LinkedListFree1_release core.<...>, then 'bt':
//    glibc says "double free detected", and the first frame in our code is
//    list_free_broken, the line with free(node).
// 2) Question: where did 'node' get a value that points to already-freed memory?
// 3) 'node' gets its values only from 'head' (first round) or from 'node = node->next'.
// 4) In a for loop, the third part runs AFTER the body: node->next is read
//    after free(node) -> use-after-free.
//
// NOTES:
// - GCC 12+ warns about this at compile time (-Wuse-after-free, enabled by -Wall).
//   The Codespace's GCC 9 does not have that warning.