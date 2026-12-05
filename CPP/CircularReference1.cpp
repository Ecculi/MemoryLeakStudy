// CircularReference1.cpp
//
// WHAT THIS EXAMPLE SHOWS:
//   A) Two objects that own each other with std::shared_ptr never get freed
//      (circular reference / reference cycle / syklinen referenssi). No 'new' or 'delete' in sight and it still leaks.
//   B) Making ONE direction non-owning (std::weak_ptr) breaks the cycle,
//      and both objects are destroyed normally.
//
// KEY RULE: a shared_ptr frees its object when use_count() drops to 0.
//           weak_ptr points to an object but does NOT increase use_count(). 
//           
// In version B, the child object only observes the parent object: it can still reach it via lock(),
// but it does not keep it alive.
//
// Manual run: on Terminal window:
// cd /workspaces/MemoryLeakStudy/CPP
// g++ -Wall -Wextra -g -fsanitize=address CircularReference1.cpp -o CircularReference1 && ./CircularReference1


#include <iostream>
#include <memory>

namespace A {  
    struct Child;
    
    struct Parent {
        std::shared_ptr<Child> child;
        Parent() {std::cout << "A::Parent created"<< std::endl;}
        ~Parent() {std::cout << "A::Parent destroyed"<< std::endl;}
    };
    
    struct Child {
        std::shared_ptr<Parent> parent;
        Child() {std::cout << "A::Child created"<< std::endl;}
        ~Child() {std::cout << "A::Child destroyed"<< std::endl;}
    };
}

namespace B {  
    struct Child;
    
    struct Parent {
        std::shared_ptr<Child> child;
        Parent() {std::cout << "B::Parent created" << std::endl;}
        ~Parent() {std::cout << "B::Parent destroyed"<< std::endl;}
    };
    
    struct Child {
        std::weak_ptr<Parent> parent;
        Child() {std::cout << "B::Child created"<< std::endl;}
        ~Child() {std::cout << "B::Child destroyed"<< std::endl;}
    };
}


void leakingCycle()
{
    auto parent = std::make_shared<A::Parent>();
    auto child = std::make_shared<A::Child>();
    
    parent->child = child;
    child->parent = parent;
    
    std::cout << "parent use_count: " << parent.use_count() << std::endl;
    std::cout << "child  use_count: " << child.use_count()  << std::endl;
}

void fixedWithWeakPtr()
{
    auto parent = std::make_shared<B::Parent>();
    auto child = std::make_shared<B::Child>();
    
    parent->child = child;
    child->parent = parent;
    
    std::cout << "parent use_count: " << parent.use_count() << std::endl;
    std::cout << "child  use_count: " << child.use_count()  << std::endl;
    
    if (auto locked = child->parent.lock()) {      // temporary shared_ptr, or nullptr if parent is gone
        std::cout << "child sees parent, use_count while locked: " << locked.use_count() << std::endl;
    }
}


int main()
{
    std::cout<< "--- A ---"<< std::endl;
    leakingCycle();
    std::cout<< std::endl<< "--- B ---"<< std::endl;
    fixedWithWeakPtr();

    return 0;
}



//This code will print (addresses will vary):
/*
--- A ---
A::Parent created
A::Child created
parent use_count: 2
child  use_count: 2

--- B ---
B::Parent created
B::Child created
parent use_count: 1
child  use_count: 2
child sees parent, use_count while locked: 2
B::Parent destroyed
B::Child destroyed

=================================================================
==4142==ERROR: LeakSanitizer: detected memory leaks

Indirect leak of 32 byte(s) in 1 object(s) allocated from:
    #0 0x76d521b46587 in operator new(unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cc:104
    #1 0x57c32463cbe0 in __gnu_cxx::new_allocator<std::_Sp_counted_ptr_inplace<A::Child, std::allocator<A::Child>, (__gnu_cxx::_Lock_policy)2> >::allocate(unsigned long, void const*) /usr/include/c++/9/ext/new_allocator.h:114
    #2 0x57c32463c5f4 in std::allocator_traits<std::allocator<std::_Sp_counted_ptr_inplace<A::Child, std::allocator<A::Child>, (__gnu_cxx::_Lock_policy)2> > >::allocate(std::allocator<std::_Sp_counted_ptr_inplace<A::Child, std::allocator<A::Child>, (__gnu_cxx::_Lock_policy)2> >&, unsigned long) /usr/include/c++/9/bits/alloc_traits.h:443
    #3 0x57c32463b79b in std::__allocated_ptr<std::allocator<std::_Sp_counted_ptr_inplace<A::Child, std::allocator<A::Child>, (__gnu_cxx::_Lock_policy)2> > > std::__allocate_guarded<std::allocator<std::_Sp_counted_ptr_inplace<A::Child, std::allocator<A::Child>, (__gnu_cxx::_Lock_policy)2> > >(std::allocator<std::_Sp_counted_ptr_inplace<A::Child, std::allocator<A::Child>, (__gnu_cxx::_Lock_policy)2> >&) /usr/include/c++/9/bits/allocated_ptr.h:97
    #4 0x57c32463aa1e in std::__shared_count<(__gnu_cxx::_Lock_policy)2>::__shared_count<A::Child, std::allocator<A::Child>>(A::Child*&, std::_Sp_alloc_shared_tag<std::allocator<A::Child> >) /usr/include/c++/9/bits/shared_ptr_base.h:677
    #5 0x57c32463a16e in std::__shared_ptr<A::Child, (__gnu_cxx::_Lock_policy)2>::__shared_ptr<std::allocator<A::Child>>(std::_Sp_alloc_shared_tag<std::allocator<A::Child> >) /usr/include/c++/9/bits/shared_ptr_base.h:1344
    #6 0x57c3246399bf in std::shared_ptr<A::Child>::shared_ptr<std::allocator<A::Child>>(std::_Sp_alloc_shared_tag<std::allocator<A::Child> >) /usr/include/c++/9/bits/shared_ptr.h:359
    #7 0x57c32463948d in std::shared_ptr<A::Child> std::allocate_shared<A::Child, std::allocator<A::Child>>(std::allocator<A::Child> const&) /usr/include/c++/9/bits/shared_ptr.h:702
    #8 0x57c324638b29 in std::shared_ptr<A::Child> std::make_shared<A::Child>() /usr/include/c++/9/bits/shared_ptr.h:718
    #9 0x57c324637795 in leakingCycle() /workspaces/MemoryLeakStudy/CPP/CircularReference1.cpp:45
    #10 0x57c324637cbd in main /workspaces/MemoryLeakStudy/CPP/CircularReference1.cpp:74
    #11 0x76d52151d082 in __libc_start_main ../csu/libc-start.c:308

Indirect leak of 32 byte(s) in 1 object(s) allocated from:
    #0 0x76d521b46587 in operator new(unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cc:104
    #1 0x57c32463caba in __gnu_cxx::new_allocator<std::_Sp_counted_ptr_inplace<A::Parent, std::allocator<A::Parent>, (__gnu_cxx::_Lock_policy)2> >::allocate(unsigned long, void const*) /usr/include/c++/9/ext/new_allocator.h:114
    #2 0x57c32463c396 in std::allocator_traits<std::allocator<std::_Sp_counted_ptr_inplace<A::Parent, std::allocator<A::Parent>, (__gnu_cxx::_Lock_policy)2> > >::allocate(std::allocator<std::_Sp_counted_ptr_inplace<A::Parent, std::allocator<A::Parent>, (__gnu_cxx::_Lock_policy)2> >&, unsigned long) /usr/include/c++/9/bits/alloc_traits.h:443
    #3 0x57c32463b393 in std::__allocated_ptr<std::allocator<std::_Sp_counted_ptr_inplace<A::Parent, std::allocator<A::Parent>, (__gnu_cxx::_Lock_policy)2> > > std::__allocate_guarded<std::allocator<std::_Sp_counted_ptr_inplace<A::Parent, std::allocator<A::Parent>, (__gnu_cxx::_Lock_policy)2> > >(std::allocator<std::_Sp_counted_ptr_inplace<A::Parent, std::allocator<A::Parent>, (__gnu_cxx::_Lock_policy)2> >&) /usr/include/c++/9/bits/allocated_ptr.h:97
    #4 0x57c32463a6b2 in std::__shared_count<(__gnu_cxx::_Lock_policy)2>::__shared_count<A::Parent, std::allocator<A::Parent>>(A::Parent*&, std::_Sp_alloc_shared_tag<std::allocator<A::Parent> >) /usr/include/c++/9/bits/shared_ptr_base.h:677
    #5 0x57c32463a00e in std::__shared_ptr<A::Parent, (__gnu_cxx::_Lock_policy)2>::__shared_ptr<std::allocator<A::Parent>>(std::_Sp_alloc_shared_tag<std::allocator<A::Parent> >) /usr/include/c++/9/bits/shared_ptr_base.h:1344
    #6 0x57c324639897 in std::shared_ptr<A::Parent>::shared_ptr<std::allocator<A::Parent>>(std::_Sp_alloc_shared_tag<std::allocator<A::Parent> >) /usr/include/c++/9/bits/shared_ptr.h:359
    #7 0x57c324639421 in std::shared_ptr<A::Parent> std::allocate_shared<A::Parent, std::allocator<A::Parent>>(std::allocator<A::Parent> const&) /usr/include/c++/9/bits/shared_ptr.h:702
    #8 0x57c3246389cb in std::shared_ptr<A::Parent> std::make_shared<A::Parent>() /usr/include/c++/9/bits/shared_ptr.h:718
    #9 0x57c324637767 in leakingCycle() /workspaces/MemoryLeakStudy/CPP/CircularReference1.cpp:44
    #10 0x57c324637cbd in main /workspaces/MemoryLeakStudy/CPP/CircularReference1.cpp:74
    #11 0x76d52151d082 in __libc_start_main ../csu/libc-start.c:308

SUMMARY: AddressSanitizer: 64 byte(s) leaked in 2 allocation(s).
*/










