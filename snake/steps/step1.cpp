#include <iostream>
#include <string>

constexpr int WIDTH = 20;
constexpr int HEIGHT = 12;

void draw() {
    std::string frame;
    frame += std::string(WIDTH * 2 + 4, '#') + "\n";
    for (int y = 0; y < HEIGHT; ++y) {
        frame += "##";
        for (int x = 0; x < WIDTH; ++x) {
            frame += "  ";
        }
        frame += "##\n";
    }
    frame += std::string(WIDTH * 2 + 4, '#') + "\n";
    std::cout << frame;
}

int main() {
    draw();
}
