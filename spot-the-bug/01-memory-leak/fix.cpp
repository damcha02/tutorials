#include <iostream>
#include <stdexcept>
#include <vector>

void process(int id) {
    std::vector<int> buffer(1024);
    if (id < 0) {
        throw std::invalid_argument("bad id");
    }
    buffer[0] = id;
    std::cout << "processed " << id << "\n";
}

int main() {
    process(1);
    try {
        process(-1);
    } catch (const std::exception& e) {
        std::cout << "error: " << e.what() << "\n";
    }
}
