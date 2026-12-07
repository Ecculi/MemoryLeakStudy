// Manual run: on Terminal window: 
// cd /workspaces/MemoryLeakStudy/CPP
// g++ -Wall -Wextra -g -fsanitize=address,undefined DanglingPointer2.cpp -o DanglingPointer2 && ./DanglingPointer2
// 
#include <iostream>

int main()
{
    int* p = nullptr;

    // This block could be a for/while loop or an if-else block
    {
        int x = 42; // x is only in scope inside this {} block
        p = &x;     // p points to x (not dangling yet)
        std::cout << "Inside block: *p = " << *p << std::endl;
    } // x goes out of scope and is destroyed here -> p is now a DANGLING POINTER!

    // p still holds the old memory address of x, but x is no longer alive
    std::cout << "After block: *p = " << *p << std::endl; // DANGLING POINTER USE -> undefined behavior

    return 0;
}

//This code will print (addresses and PID's will vary):
/*
Inside block: *p = 42
=================================================================
==10348==ERROR: AddressSanitizer: stack-use-after-scope on address 0x7ffc855ca280 at pc 0x5d6aa55af83c bp 0x7ffc855ca240 sp 0x7ffc855ca230
READ of size 4 at 0x7ffc855ca280 thread T0
    #0 0x5d6aa55af83b in main /workspaces/MemoryLeakStudy/CPP/DanglingPointer2.cpp:19
    #1 0x748e9c8b9082 in __libc_start_main ../csu/libc-start.c:308
    #2 0x5d6aa55af2ad in _start (/workspaces/MemoryLeakStudy/CPP/DanglingPointer2+0x22ad)

Address 0x7ffc855ca280 is located in stack of thread T0 at offset 32 in frame
    #0 0x5d6aa55af378 in main /workspaces/MemoryLeakStudy/CPP/DanglingPointer2.cpp:8

  This frame has 1 object(s):
    [32, 36) 'x' (line 13) <== Memory access at offset 32 is inside this variable
HINT: this may be a false positive if your program uses some custom stack unwind mechanism, swapcontext or vfork
      (longjmp and C++ exceptions *are* supported)
SUMMARY: AddressSanitizer: stack-use-after-scope /workspaces/MemoryLeakStudy/CPP/DanglingPointer2.cpp:19 in main
Shadow bytes around the buggy address:
  0x100010ab1400: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x100010ab1410: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x100010ab1420: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x100010ab1430: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x100010ab1440: 00 00 00 00 00 00 00 00 00 00 00 00 f1 f1 f1 f1
=>0x100010ab1450:[f8]f3 f3 f3 00 00 00 00 00 00 00 00 00 00 00 00
  0x100010ab1460: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x100010ab1470: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x100010ab1480: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x100010ab1490: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x100010ab14a0: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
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
==10348==ABORTING
*/
