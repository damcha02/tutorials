#include <iostream>

int main() {
    int temps[5] = {21, 19, 23, 25, 22};
    int sum = 0;

    for (int i = 0; i <= 5; ++i) {
        sum += temps[i];
    }
    std::cout << "average: " << sum / 5 << "\n";
}
