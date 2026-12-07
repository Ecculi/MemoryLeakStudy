// Manual run: on Terminal window:
// cd /workspaces/MemoryLeakStudy/CPP
// g++ -Wall -Wextra -g -fsanitize=address,undefined VirtualDestructor1.cpp -o VirtualDestructor1 && ./VirtualDestructor1
//
// To see the LEAK report instead of the type-mismatch error (see end of file):
// ASAN_OPTIONS=new_delete_type_mismatch=0 ./VirtualDestructor1

#include <iostream>
#include <memory>
#include <vector>

namespace A {                       // version A: base destructor IS virtual -> no leak
    struct Base {
        virtual ~Base() { std::cout << "A::Base destroyed" << std::endl; }
    };

    struct Derived : Base {
        std::vector<int> buffer = std::vector<int>(100);   // owns 100 * 4 = 400 bytes on the heap
        ~Derived() override { std::cout << "A::Derived destroyed" << std::endl; }
    };
}

namespace B {                       // version B: base destructor is NOT virtual -> leak
    struct Base {
        ~Base() { std::cout << "B::Base destroyed" << std::endl; }
    };

    struct Derived : Base {
        std::vector<int> buffer = std::vector<int>(100);
        ~Derived() { std::cout << "B::Derived destroyed" << std::endl; }
    };
}

int main()
{
    std::cout << "--- A ---" << std::endl;
    {
        // unique_ptr<Base> will call 'delete' on a Base* when the block ends.
        std::unique_ptr<A::Base> p = std::make_unique<A::Derived>();
    }   // virtual: the call goes through the vtable to the real type -> ~Derived(), then ~Base()

    std::cout << std::endl << "--- B ---" << std::endl;
    {
        std::unique_ptr<B::Base> p = std::make_unique<B::Derived>();
    }   // non-virtual: the compiler only knows the static type (Base) -> calls ~Base() only

    return 0;
}



//This code will print (addresses will vary):
/*
--- A ---
A::Derived destroyed
A::Base destroyed

--- B ---
B::Base destroyed
=================================================================
==32554==ERROR: AddressSanitizer: new-delete-type-mismatch on 0x603000000040 in thread T0:
  object passed to delete has wrong type:
  size of the allocated type:   24 bytes;
  size of the deallocated type: 1 bytes.
    #0 0x78c8f1de1c65 in operator delete(void*, unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cc:177
    #1 0x59404a1d24c8 in std::default_delete<B::Base>::operator()(B::Base*) const /usr/include/c++/9/bits/unique_ptr.h:81
    #2 0x59404a1d0e1b in std::unique_ptr<B::Base, std::default_delete<B::Base> >::~unique_ptr() /usr/include/c++/9/bits/unique_ptr.h:292
    #3 0x59404a1ce9c8 in main /workspaces/MemoryLeakStudy/CPP/VirtualDestructor1.cpp:44
    #4 0x78c8f0e4a082 in __libc_start_main ../csu/libc-start.c:308
    #5 0x59404a1ce3ed in _start (/workspaces/MemoryLeakStudy/CPP/VirtualDestructor1+0x113ed)

0x603000000040 is located 0 bytes inside of 24-byte region [0x603000000040,0x603000000058)
allocated by thread T0 here:
    #0 0x78c8f1de0587 in operator new(unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cc:104
    #1 0x59404a1d07d1 in std::_MakeUniq<B::Derived>::__single_object std::make_unique<B::Derived>() /usr/include/c++/9/bits/unique_ptr.h:857
    #2 0x59404a1ce96a in main /workspaces/MemoryLeakStudy/CPP/VirtualDestructor1.cpp:44
    #3 0x78c8f0e4a082 in __libc_start_main ../csu/libc-start.c:308

SUMMARY: AddressSanitizer: new-delete-type-mismatch ../../../../src/libsanitizer/asan/asan_new_delete.cc:177 in operator delete(void*, unsigned long)
==32554==HINT: if you don't care about these errors you may set ASAN_OPTIONS=new_delete_type_mismatch=0
==32554==ABORTING
*/