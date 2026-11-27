#include <algorithm>
#include <chrono>
#include <deque>
#include <iostream>
#include <string>
#include <thread>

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
    std::string frame = "\x1b[H";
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
    std::cout << frame << std::flush;
}

int main() {
    std::deque<Point> snake = {{10, 6}, {9, 6}, {8, 6}};
    Point dir{1, 0};
    std::cout << "\x1b[2J";

    while (true) {
        Point head{snake.front().x + dir.x, snake.front().y + dir.y};
        head.x = (head.x + WIDTH) % WIDTH;
        head.y = (head.y + HEIGHT) % HEIGHT;
        snake.push_front(head);
        snake.pop_back();

        draw(snake);
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
    }
}
