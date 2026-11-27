#include <algorithm>
#include <chrono>
#include <deque>
#include <iostream>
#include <random>
#include <string>
#include <thread>

#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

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

class Terminal {
public:
    Terminal() {
        tcgetattr(STDIN_FILENO, &original_);
        termios raw = original_;
        raw.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
        flags_ = fcntl(STDIN_FILENO, F_GETFL);
        fcntl(STDIN_FILENO, F_SETFL, flags_ | O_NONBLOCK);
        std::cout << "\x1b[?25l";
    }

    ~Terminal() {
        tcsetattr(STDIN_FILENO, TCSANOW, &original_);
        fcntl(STDIN_FILENO, F_SETFL, flags_);
        std::cout << "\x1b[?25h" << std::flush;
    }

    int readKey() {
        char c;
        return read(STDIN_FILENO, &c, 1) == 1 ? c : -1;
    }

private:
    termios original_;
    int flags_;
};

void draw(const std::deque<Point>& snake, Point food, int score) {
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
            } else if (p == food) {
                frame += "\x1b[91m()\x1b[0m";
            } else {
                frame += "  ";
            }
        }
        frame += "##\n";
    }
    frame += std::string(WIDTH * 2 + 4, '#') + "\n";
    frame += "Score: " + std::to_string(score) + "\n";
    std::cout << frame << std::flush;
}

int main() {
    Terminal term;
    std::deque<Point> snake = {{10, 6}, {9, 6}, {8, 6}};
    Point dir{1, 0};
    std::cout << "\x1b[2J";

    std::mt19937 rng(std::random_device{}());
    auto randomFood = [&]() {
        std::uniform_int_distribution<int> rx(0, WIDTH - 1), ry(0, HEIGHT - 1);
        Point p;
        do {
            p = {rx(rng), ry(rng)};
        } while (contains(snake, p));
        return p;
    };
    Point food = randomFood();
    int score = 0;
    int delay = 150;

    while (true) {
        for (int key = term.readKey(); key != -1; key = term.readKey()) {
            if (key == 'w' && dir.y == 0) dir = {0, -1};
            else if (key == 's' && dir.y == 0) dir = {0, 1};
            else if (key == 'a' && dir.x == 0) dir = {-1, 0};
            else if (key == 'd' && dir.x == 0) dir = {1, 0};
            else if (key == 'q') return 0;
        }

        Point head{snake.front().x + dir.x, snake.front().y + dir.y};
        bool hitWall = head.x < 0 || head.x >= WIDTH || head.y < 0 || head.y >= HEIGHT;
        if (hitWall || contains(snake, head)) {
            break;
        }
        snake.push_front(head);
        if (head == food) {
            ++score;
            delay = std::max(60, delay - 8);
            food = randomFood();
        } else {
            snake.pop_back();
        }

        draw(snake, food, score);
        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
    }

    std::cout << "Game over! Final score: " << score << "\n";
}
