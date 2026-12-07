// LogicalLeak1.cpp
//
// WHAT THIS SHOWS:
//   A "logical leak": memory that is still reachable, but never needed again.
//   A) Bounded cache: old entries are removed -> memory use stays flat.
//   B) Unbounded cache: nothing is ever removed -> memory use grows forever.
//
// KEY POINT: AddressSanitizer reports NOTHING for version B.
//   LeakSanitizer only finds memory that can no longer be REACHED.
//   Here everything is still reachable through the cache, so for the tool
//   it is not a leak - even though the program will eventually run out of memory.
//
// Manual run: on Terminal window:
// cd /workspaces/MemoryLeakStudy/CPP
// g++ -Wall -Wextra -g -fsanitize=address,undefined LogicalLeak1.cpp -o LogicalLeak1 && ./LogicalLeak1

#include <iostream>
#include <map>
#include <memory>
#include <vector>

struct Image {
    std::vector<char> pixels = std::vector<char>(1024 * 1024);   // 1 MB on the heap
};

namespace A {                       // version A: bounded cache -> no logical leak
    const std::size_t MAX_ENTRIES = 10;
    std::map<int, std::shared_ptr<Image>> cache;

    std::shared_ptr<Image> getImage(int id)
    {
        auto it = cache.find(id);
        if (it != cache.end())
            return it->second;                   // already cached

        if (cache.size() >= MAX_ENTRIES)
            cache.erase(cache.begin());          // remove the oldest (smallest id) entry

        auto image = std::make_shared<Image>();
        cache[id] = image;
        return image;
    }
}

namespace B {                       // version B: unbounded cache -> logical leak
    std::map<int, std::shared_ptr<Image>> cache;

    std::shared_ptr<Image> getImage(int id)
    {
        auto it = cache.find(id);
        if (it != cache.end())
            return it->second;                   // already cached

        auto image = std::make_shared<Image>();
        cache[id] = image;                       // added... and never removed
        return image;
    }
}

int main()
{
    std::cout << "--- A ---" << std::endl;
    for (int i = 1; i <= 100; ++i) {
        A::getImage(i);                          // every request is a new image (e.g. new user)
        if (i % 20 == 0)
            std::cout << "requests: " << i << "  cached images: " << A::cache.size()
                      << "  memory: ~" << A::cache.size() << " MB" << std::endl;
    }

    std::cout << std::endl << "--- B ---" << std::endl;
    for (int i = 1; i <= 100; ++i) {
        B::getImage(i);
        if (i % 20 == 0)
            std::cout << "requests: " << i << "  cached images: " << B::cache.size()
                      << "  memory: ~" << B::cache.size() << " MB" << std::endl;
    }

    std::cout << std::endl << "end of main" << std::endl;
    return 0;
}   // global caches are destroyed AFTER main -> all memory is freed -> LeakSanitizer sees nothing


// This code will print:
/*
--- A ---
requests: 20  cached images: 10  memory: ~10 MB
requests: 40  cached images: 10  memory: ~10 MB
requests: 60  cached images: 10  memory: ~10 MB
requests: 80  cached images: 10  memory: ~10 MB
requests: 100  cached images: 10  memory: ~10 MB

--- B ---
requests: 20  cached images: 20  memory: ~20 MB
requests: 40  cached images: 40  memory: ~40 MB
requests: 60  cached images: 60  memory: ~60 MB
requests: 80  cached images: 80  memory: ~80 MB
requests: 100  cached images: 100  memory: ~100 MB

end of main
                                                             <- NO AddressSanitizer report, exit code 0
*/

// In server that runs for weeks or months, B never reaches "exit": it just keeps growing
// until the machine runs out of memory. 
