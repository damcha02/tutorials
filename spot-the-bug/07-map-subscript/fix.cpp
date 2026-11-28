#include <iostream>
#include <map>
#include <string>

int main() {
    std::map<std::string, int> stock = {{"apple", 5}, {"pear", 2}};

    for (const char* item : {"apple", "banana", "pear"}) {
        auto it = stock.find(item);
        if (it != stock.end() && it->second > 0) {
            std::cout << item << ": in stock\n";
        }
    }
    std::cout << "products: " << stock.size() << "\n";
}
