// Manual run: on Terminal window: 
// cd /workspaces/MemoryLeakStudy/CPP
// g++ -Wall -Wextra -g -fsanitize=address HeapMemoryLeak1.cpp -o HeapMemoryLeak1 && ./HeapMemoryLeak1

#include <iostream>
#include <memory>

void leaks() {
    int* number = new int(123);              // allocated on the heap
    std::cout << "leaks(): " << *number << std::endl;

    //delete number;                         // missing delete -> memory leak
}                                           

void doesNotLeak() {
    auto number = std::make_unique<int>(123); // allocated on the heap
    std::cout << "doesNotLeak(): " << *number << std::endl;
}                                           // unique_ptr's destructor frees the memory

int main() {
    leaks();
    doesNotLeak();
}

//This code will print (addresses will vary):
/*
leaks(): 123
doesNotLeak(): 123

=================================================================
==23168==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 4 byte(s) in 1 object(s) allocated from:
    #0 0x7ff30a5e1587 in operator new(unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cc:104
    #1 0x562e33d3e3de in leaks() /workspaces/MemoryLeakStudy/CPP/HeapMemoryLeak1.cpp:9
    #2 0x562e33d3e6db in main /workspaces/MemoryLeakStudy/CPP/HeapMemoryLeak1.cpp:21
    #3 0x7ff309fb8082 in __libc_start_main ../csu/libc-start.c:308

SUMMARY: AddressSanitizer: 4 byte(s) leaked in 1 allocation(s).
*/