#include <algorithm>
#include <deque>
#include <iostream>
#include <string>

constexpr int WIDTH = 20;
constexpr int HEIGHT = 12;

struct Point {
    int x, y;
};

bool operator==(Point a, Point b) {
    return a.x == b.x && a.y == b.y;
}

bool contains(const std::deque<Point>& snake, Point p) {
    return std::find(snake.begin(), snake.end(), p) != snake.end();
}

void draw(const std::deque<Point>& snake) {
    std::string frame;
    frame += std::string(WIDTH * 2 + 4, '#') + "\n";
    for (int y = 0; y < HEIGHT; ++y) {
        frame += "##";
        for (int x = 0; x < WIDTH; ++x) {
            Point p{x, y};
            if (p == snake.front()) {
                frame += "\x1b[1;92m██\x1b[0m";
            } else if (contains(snake, p)) {
                frame += "\x1b[32m██\x1b[0m";
            } else {
                frame += "  ";
            }
        }
        frame += "##\n";
    }
    frame += std::string(WIDTH * 2 + 4, '#') + "\n";
    std::cout << frame;
}

int main() {
    std::deque<Point> snake = {{10, 6}, {9, 6}, {8, 6}};
    draw(snake);
}
