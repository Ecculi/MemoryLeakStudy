// Manual run: on Terminal window: 
// cd /workspaces/MemoryLeakStudy/CPP
// g++ -Wall -Wextra -g -fsanitize=address DanglingPointer1.cpp -o DanglingPointer1 && ./DanglingPointer1
// 
#include <iostream>

int main()
{
    int *p1 = new int[10]; // allocated on the heap (not dangling yet)
    *p1 = 42;

    int *p2 = p1; // p2 points to the same memory (not dangling yet)
    std::cout << "A: p1:" << *p1 << " p2:" << *p2 << std::endl;

    delete[] p1; // MEMORY FREED: from this point on, BOTH p1 AND p2 are dangling pointers!
    std::cout << "B: p1:" << *p1 << " p2:" << *p2 << std::endl; // DANGLING POINTER USE (p1 and p2) -> often crashes here

    p1 = nullptr; // p1 is no longer a dangling pointer, it is nullptr (p2 is STILL a dangling pointer)
    std::cout << "C: p1:" << *p1 << " p2:" << *p2 << std::endl; // *p1 = nullptr dereference, *p2 = DANGLING POINTER USE

    return 0;
}


//This code will print (addresses and PID's will vary):
/*
- if  '-fsanitize=address' compilation flag is NOT used, print out will be:
A: p1:42 p2:42
B: p1:1169201891 p2:1169201891

...Program finished with exit code 139


- if  '-fsanitize=address' compilation flag is  used, print out will be:
A: p1:42 p2:42
=================================================================
==7269==ERROR: AddressSanitizer: heap-use-after-free on address 0x604000000010 at pc 0x5c9538cca49a bp 0x7fffbde1d740 sp 0x7fffbde1d730
READ of size 4 at 0x604000000010 thread T0
    #0 0x5c9538cca499 in main /workspaces/MemoryLeakStudy/CPP/DanglingPointer1.cpp:16
    #1 0x72295b887082 in __libc_start_main ../csu/libc-start.c:308
    #2 0x5c9538cca24d in _start (/workspaces/MemoryLeakStudy/CPP/DanglingPointer1+0x124d)

0x604000000010 is located 0 bytes inside of 40-byte region [0x604000000010,0x604000000038)
freed by thread T0 here:
    #0 0x72295beb16ef in operator delete[](void*) ../../../../src/libsanitizer/asan/asan_new_delete.cc:168
    #1 0x5c9538cca44b in main /workspaces/MemoryLeakStudy/CPP/DanglingPointer1.cpp:15
    #2 0x72295b887082 in __libc_start_main ../csu/libc-start.c:308

previously allocated by thread T0 here:
    #0 0x72295beb0787 in operator new[](unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cc:107
    #1 0x5c9538cca31e in main /workspaces/MemoryLeakStudy/CPP/DanglingPointer1.cpp:9
    #2 0x72295b887082 in __libc_start_main ../csu/libc-start.c:308

SUMMARY: AddressSanitizer: heap-use-after-free /workspaces/MemoryLeakStudy/CPP/DanglingPointer1.cpp:16 in main
Shadow bytes around the buggy address:
  0x0c087fff7fb0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x0c087fff7fc0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x0c087fff7fd0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x0c087fff7fe0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x0c087fff7ff0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
=>0x0c087fff8000: fa fa[fd]fd fd fd fd fa fa fa fa fa fa fa fa fa
  0x0c087fff8010: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
  0x0c087fff8020: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
  0x0c087fff8030: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
  0x0c087fff8040: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
  0x0c087fff8050: fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa fa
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
==7269==ABORTING
*/
