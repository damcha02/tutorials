#include <iostream>
#include <memory>
#include <string>

struct Person {
    std::string name;
    std::shared_ptr<Person> friend_;

    explicit Person(std::string n) : name(std::move(n)) {}
    ~Person() { std::cout << "bye " << name << "\n"; }
};

int main() {
    auto alice = std::make_shared<Person>("alice");
    auto bob = std::make_shared<Person>("bob");
    alice->friend_ = bob;
    bob->friend_ = alice;
    std::cout << "end of main\n";
}
