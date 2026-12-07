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
    std::cout << "A: p1:" << *p1 << " p2:" << *p2 << std::endl;      // OK: memory is valid

    delete[] p1; // MEMORY FREED: from this point on, BOTH p1 AND p2 are dangling pointers!
    // Printing the pointer VALUES (addresses) is safe, reading what they point to is not.
    std::cout << "B: p1:" << p1 << " p2:" << p2
              << "  <- both still hold the old address, nothing shows the memory is gone" << std::endl;

    p1 = nullptr; // p1 is no longer a dangling pointer, it is nullptr (p2 is STILL a dangling pointer)
    std::cout << "C: p1 is " << (p1 ? "NOT null" : "null -> can be checked safely")
              << ", p2 is " << (p2 ? "NOT null -> looks valid, but is dangling!" : "null") << std::endl;

    // DANGLING POINTER USE: run this LAST, because it can crash the program.
    std::cout << "D: p2:" << *p2 << std::endl;   // heap-use-after-free -> garbage or crash

    return 0;
}


//This code will print (addresses and PID's will vary):
/*
A: p1:42 p2:42
B: p1:0x604000000010 p2:0x604000000010  <- both still hold the old address, nothing shows the memory is gone
C: p1 is null -> can be checked safely, p2 is NOT null -> looks valid, but is dangling!
=================================================================
==34797==ERROR: AddressSanitizer: heap-use-after-free on address 0x604000000010 at pc 0x583e208e5e59 bp 0x7fffb63e0690 sp 0x7fffb63e0680
READ of size 4 at 0x604000000010 thread T0
    #0 0x583e208e5e58 in main /workspaces/MemoryLeakStudy/CPP/DanglingPointer1.cpp:25
    #1 0x77bbb1d7b082 in __libc_start_main ../csu/libc-start.c:308
    #2 0x583e208e52cd in _start (/workspaces/MemoryLeakStudy/CPP/DanglingPointer1+0x32cd)

0x604000000010 is located 0 bytes inside of 40-byte region [0x604000000010,0x604000000038)
freed by thread T0 here:
    #0 0x77bbb2d126ef in operator delete[](void*) ../../../../src/libsanitizer/asan/asan_new_delete.cc:168
    #1 0x583e208e5803 in main /workspaces/MemoryLeakStudy/CPP/DanglingPointer1.cpp:15
    #2 0x77bbb1d7b082 in __libc_start_main ../csu/libc-start.c:308

previously allocated by thread T0 here:
    #0 0x77bbb2d11787 in operator new[](unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cc:107
    #1 0x583e208e539f in main /workspaces/MemoryLeakStudy/CPP/DanglingPointer1.cpp:9
    #2 0x77bbb1d7b082 in __libc_start_main ../csu/libc-start.c:308

SUMMARY: AddressSanitizer: heap-use-after-free /workspaces/MemoryLeakStudy/CPP/DanglingPointer1.cpp:25 in main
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
==34797==ABORTING
*/
