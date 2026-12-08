// CopyAssignmentLeak1.cpp
//
// WHAT THIS SHOWS:
//   A class that owns heap memory through a raw pointer, with a hand-written
//   copy assignment operator (operator=) that overwrites the pointer
//   without freeing the old buffer first -> the old buffer leaks.
//
// KEY RULE: before overwriting the last pointer to a heap block, free the block
//           (or hand the pointer to someone else). Otherwise nothing can reach it anymore.
//
// Manual run: on Terminal window:
// cd /workspaces/MemoryLeakStudy/CPP
// g++ -Wall -Wextra -g -fsanitize=address,undefined CopyAssignmentLeak1.cpp -o CopyAssignmentLeak1 && ./CopyAssignmentLeak1

#include <cstring>
#include <iostream>

class Message {
public:
    explicit Message(const char* text)
    {
        length = std::strlen(text);
        data = new char[length + 1];        // +1 for the terminating '\0'
        std::strcpy(data, text);
    }

    ~Message()
    {
        delete[] data;
    }

    Message(const Message&) = delete;       // copy constructor disabled: keeps the example focused on operator=

    // VERSION A (active): contains the memory leak.
    // FIX: uncomment 'delete[] data;'. The old buffer ("World") must be freed
    // BEFORE 'data' is overwritten, otherwise no pointer to it remains -> 6-byte leak.
    Message& operator=(const Message& other)
    {
        if (this != &other) {               // self-assignment check: same object -> do nothing
            // delete[] data;
            length = other.length;
            data = new char[length + 1];    // overwrites the only pointer to the "World" buffer
            std::strcpy(data, other.data);
        }
        return *this;
    }

    // VERSION B (better fix): use this INSTEAD of version A (only one operator= can exist).
    // Weakness of A's fix: if 'new' throws std::bad_alloc AFTER 'delete[] data;',
    // 'data' is left as a dangling pointer. When the object is later destroyed,
    // the destructor runs 'delete[] data;' a second time on the same address -> double free.
    // B allocates and copies first, and frees the old buffer only after that succeeds,
    // so a failing 'new' leaves the object unchanged (strong exception guarantee).
    /*
    Message& operator=(const Message& other)
    {
        if (this != &other) {
            char* newData = new char[other.length + 1];   // 1) allocate first: if this throws, *this is untouched
            std::strcpy(newData, other.data);             // 2) copy
            delete[] data;                                // 3) free the old buffer only now
            data = newData;                               // 4) take ownership of the new buffer
            length = other.length;
        }
        return *this;
    }
    */

    const char* text() const { return data; }

private:
    char* data;
    std::size_t length;
};

int main()
{
    Message greeting("Hello");
    Message target("World");

    target = greeting;                      // calls target.operator=(greeting)

    std::cout << greeting.text() << " " << target.text() << std::endl;
    return 0;
}


// This code will print (addresses and PIDs will vary):
/*
VERSION A (leaking):

Hello Hello

=================================================================
==3517==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 6 byte(s) in 1 object(s) allocated from:
    #0 0x7dafc8a44787 in operator new[](unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cc:107
    #1 0x558c288628f6 in Message::Message(char const*) /workspaces/MemoryLeakStudy/CPP/CopuAssignmentLeak1.cpp:23
    #2 0x558c288624eb in main /workspaces/MemoryLeakStudy/CPP/CopuAssignmentLeak1.cpp:78
    #3 0x7dafc7aae082 in __libc_start_main ../csu/libc-start.c:308

SUMMARY: AddressSanitizer: 6 byte(s) leaked in 1 allocation(s).


VERSION A with 'delete[] data;' uncommented, or VERSION B:

Hello Hello
                                                               <- no report, exit code 0
*/

