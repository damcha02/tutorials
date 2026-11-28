#include <iostream>
#include <string>

class Buffer {
public:
    explicit Buffer(const char* text) : data_(text) {}
    const char* str() const { return data_.c_str(); }

private:
    std::string data_;
};

int main() {
    Buffer a("hello");
    Buffer b = a;
    std::cout << b.str() << "\n";
}
