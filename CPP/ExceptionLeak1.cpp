// Manual run: on Terminal window: 
// cd /workspaces/MemoryLeakStudy/CPP
// g++ -Wall -Wextra -g -fsanitize=address,undefined ExecptionLeak1.cpp -o ExecptionLeak1 && ./ExecptionLeak1
// 

#include <iostream>
#include <memory>
#include <stdexcept>

void processWithRawPointer(bool fail)      // version A: leaks
{
    int *data = new int[100];
    std::cout << "processing raw pointer..." << std::endl;
    if (fail) throw std::runtime_error("Simulated failure in processWithRawPointer");
    delete[] data;                          // <- skipped when the exception is thrown -> LEAK
    std::cout << "DONE" << std::endl;
}

void processWithUniquePtr(bool fail)       // version B: does not leak
{
    auto data = std::make_unique<int[]>(100);
    std::cout << "processing Unique pointer..." << std::endl;
    if (fail) throw std::runtime_error("Simulated failure in processWithUniquePtr");
    std::cout << "DONE" << std::endl;
}   // no delete needed: unique_ptr's destructor runs during stack unwinding, also on exception

int main()
{
    try { processWithRawPointer(true); }
    catch (const std::exception& e) {      // catch by const reference: no copy, no slicing
        std::cerr << "Caught: " << e.what() << std::endl;
    }

    try { processWithUniquePtr(true); }
    catch (const std::exception& e) {
        std::cerr << "Caught: " << e.what() << std::endl;
    }

    return 0;
}

//This code will print (addresses and PID's will vary):
/*
processing raw pointer...
Caught: Simulated failure in processWithRawPointer
processing Unique pointer...
Caught: Simulated failure in processWithUniquePtr

=================================================================
==24360==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 400 byte(s) in 1 object(s) allocated from:
    #0 0x776421e65787 in operator new[](unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cc:107
    #1 0x5631f545a506 in processWithRawPointer(bool) /workspaces/MemoryLeakStudy/CPP/ExceptionLeak1.cpp:12
    #2 0x5631f545ab98 in main /workspaces/MemoryLeakStudy/CPP/ExceptionLeak1.cpp:29
    #3 0x776420ecf082 in __libc_start_main ../csu/libc-start.c:308

SUMMARY: AddressSanitizer: 400 byte(s) leaked in 1 allocation(s).
*/
