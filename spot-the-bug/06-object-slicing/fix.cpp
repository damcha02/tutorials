#include <iostream>
#include <memory>
#include <vector>

struct Animal {
    virtual ~Animal() = default;
    virtual const char* sound() const { return "..."; }
};
struct Dog : Animal {
    const char* sound() const override { return "woof"; }
};
struct Cat : Animal {
    const char* sound() const override { return "meow"; }
};

int main() {
    std::vector<std::unique_ptr<Animal>> zoo;
    zoo.push_back(std::make_unique<Dog>());
    zoo.push_back(std::make_unique<Cat>());
    for (const auto& a : zoo) {
        std::cout << a->sound() << "\n";
    }
}
