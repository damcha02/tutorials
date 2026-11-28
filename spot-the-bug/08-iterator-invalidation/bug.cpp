#include <iostream>
#include <vector>

int main() {
    std::vector<int> scores = {40, 75, 90};

    for (int s : scores) {
        if (s >= 75) {
            scores.push_back(s + 5);  // bonus round
        }
        std::cout << s << "\n";
    }
}
