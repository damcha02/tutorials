#include <iostream>
#include <vector>

int main() {
    std::vector<int> scores = {40, 75, 90};

    const std::size_t n = scores.size();
    for (std::size_t i = 0; i < n; ++i) {
        int s = scores[i];
        if (s >= 75) {
            scores.push_back(s + 5);  // bonus round
        }
        std::cout << s << "\n";
    }
    std::cout << "scores: " << scores.size() << "\n";
}
