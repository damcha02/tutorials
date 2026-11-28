#include <cstring>
#include <iostream>

class Buffer {
public:
    explicit Buffer(const char* text) {
        data_ = new char[std::strlen(text) + 1];
        std::strcpy(data_, text);
    }
    ~Buffer() { delete[] data_; }
    const char* str() const { return data_; }

private:
    char* data_;
};

int main() {
    Buffer a("hello");
    Buffer b = a;
    std::cout << b.str() << "\n";
}
