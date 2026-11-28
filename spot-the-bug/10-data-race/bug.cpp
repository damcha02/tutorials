#include <iostream>
#include <thread>

int counter = 0;

void work() {
    for (int i = 0; i < 1'000'000; ++i) {
        ++counter;
    }
}

int main() {
    std::thread a(work);
    std::thread b(work);
    a.join();
    b.join();
    std::cout << "counter = " << counter << "\n";
}
