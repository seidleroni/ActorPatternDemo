#include <iostream>

#include "etl/vector.h"
#include "etl/string.h"

int main()
{
    std::cout << "Hello from ETL!\n\n";

    // Prove ETL containers work
    etl::vector<int, 5> numbers;
    numbers.push_back(10);
    numbers.push_back(20);
    numbers.push_back(30);

    std::cout << "etl::vector contents: ";
    for (auto n : numbers)
    {
        std::cout << n << " ";
    }
    std::cout << "\n";

    etl::string<32> greeting("Active Object Pattern Demo");
    std::cout << "etl::string: " << greeting.c_str() << "\n";
    std::cout << "  capacity: " << greeting.capacity() << "\n";
    std::cout << "  size:     " << greeting.size() << "\n";

    return 0;
}
