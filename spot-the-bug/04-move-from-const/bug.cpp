#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
    const std::string big(1'000'000, 'x');
    std::vector<std::string> store;

    store.push_back(std::move(big));

    std::cout << "big still has " << big.size() << " chars\n";
}
