// Manual run: on Terminal window: 
// cd CPP
// g++ -Wall -Wextra -g -fsanitize=address HeapMemoryLeak1.cpp -o HeapMemoryLeak1 && ./HeapMemoryLeak1

#include <iostream>
#include <memory>

void leaks() {
    int* number = new int(123);              // allocated on the heap
    std::cout << "leaks(): " << *number << std::endl;

    //delete number                         // missing delete -> memory leak
}                                           

void doesNotLeak() {
    auto number = std::make_unique<int>(123); // allocated on the heap
    std::cout << "doesNotLeak(): " << *number << std::endl;
}                                           // unique_ptr's destructor frees the memory

int main() {
    leaks();
    doesNotLeak();
}