#include <iostream>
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
    std::vector<Animal> zoo;
    zoo.push_back(Dog{});
    zoo.push_back(Cat{});
    for (const auto& a : zoo) {
        std::cout << a.sound() << "\n";
    }
}
