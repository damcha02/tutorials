#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <deque>
#include <functional>
#include <iostream>
#include <queue>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

constexpr int WIDTH = 20;
constexpr int HEIGHT = 12;

struct Point {
    int x, y;
};

bool operator==(Point a, Point b) { return a.x == b.x && a.y == b.y; }
bool operator!=(Point a, Point b) { return !(a == b); }
Point operator+(Point a, Point b) { return {a.x + b.x, a.y + b.y}; }
Point operator-(Point a, Point b) { return {a.x - b.x, a.y - b.y}; }

const std::array<Point, 4> DIRS = {{{0, -1}, {1, 0}, {0, 1}, {-1, 0}}};

bool contains(const std::deque<Point>& snake, Point p) {
    return std::find(snake.begin(), snake.end(), p) != snake.end();
}

bool inside(Point p) { return p.x >= 0 && p.x < WIDTH && p.y >= 0 && p.y < HEIGHT; }

int distance(Point a, Point b) { return std::abs(a.x - b.x) + std::abs(a.y - b.y); }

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

// The rules of Snake, with no keyboard and no drawing, so a bot can play it.
struct Game {
    std::deque<Point> snake;
    Point dir{1, 0};
    Point food{0, 0};
    int score = 0;
    int hunger = 0;  // moves since the last food
    bool over = false;
    std::mt19937 rng;

    explicit Game(unsigned seed) : rng(seed) { reset(); }

    void reset() {
        snake = {{10, 6}, {9, 6}, {8, 6}};
        dir = {1, 0};
        score = 0;
        hunger = 0;
        over = false;
        placeFood();
    }

    void placeFood() {
        if (static_cast<int>(snake.size()) == WIDTH * HEIGHT) {
            over = true;  // the board is full: a perfect game
            return;
        }
        std::uniform_int_distribution<int> rx(0, WIDTH - 1), ry(0, HEIGHT - 1);
        do {
            food = {rx(rng), ry(rng)};
        } while (contains(snake, food));
    }

    // Would moving the head onto p kill the snake?
    // The tail moves out of the way on the same tick, unless we are eating.
    bool blocked(Point p) const {
        if (!inside(p)) return true;
        auto end = (p == food) ? snake.end() : snake.end() - 1;
        return std::find(snake.begin(), end, p) != end;
    }

    void step(Point newDir) {
        dir = newDir;
        Point head = snake.front() + dir;
        if (blocked(head)) {
            over = true;
            return;
        }
        bool eats = head == food;
        if (!eats) snake.pop_back();
        snake.push_front(head);
        if (eats) {
            ++score;
            hunger = 0;
            placeFood();
        } else if (++hunger > WIDTH * HEIGHT * 2) {
            over = true;  // stuck in a loop: starved
        }
    }
};

// A body piece, drawn as a line that bends towards the pieces before and after it.
// That way you can follow the snake even when parts of it lie side by side.
std::string bodyPiece(const Game& g, int i) {
    Point a = g.snake[i - 1] - g.snake[i], b = g.snake[i + 1] - g.snake[i];
    auto has = [&](Point d) { return a == d || b == d; };
    bool up = has({0, -1}), down = has({0, 1}), left = has({-1, 0}), right = has({1, 0});
    const char* line = up && down ? "║" : left && right ? "═" : down && right ? "╔" : down && left ? "╗" : up && right ? "╚" : "╝";
    return std::string(line) + (right ? "═" : " ");
}

void draw(const Game& g, const std::string& label) {
    // Which piece of the snake is on each cell: 0 is the head, -1 means empty.
    std::vector<int> piece(WIDTH * HEIGHT, -1);
    int last = static_cast<int>(g.snake.size()) - 1;
    for (int i = 0; i <= last; ++i) piece[g.snake[i].y * WIDTH + g.snake[i].x] = i;

    std::string frame = "\x1b[H";
    frame += std::string(WIDTH * 2 + 4, '#') + "\n";
    for (int y = 0; y < HEIGHT; ++y) {
        frame += "##";
        for (int x = 0; x < WIDTH; ++x) {
            int i = piece[y * WIDTH + x];
            if (i == 0) {
                // The head: two black eyes on the side it's moving towards.
                const char* eyes = g.dir.x > 0 ? " :" : g.dir.x < 0 ? ": " : g.dir.y < 0 ? "''" : "..";
                frame += std::string("\x1b[1;30;102m") + eyes + "\x1b[0m";
            } else if (i == last) {
                frame += "\x1b[30;42m░░\x1b[0m";  // the tail tip: shaded, so you can tell which end is which
            } else if (i > 0) {
                frame += "\x1b[30;42m" + bodyPiece(g, i) + "\x1b[0m";
            } else if (Point{x, y} == g.food) {
                frame += "\x1b[91m()\x1b[0m";
            } else {
                frame += "  ";
            }
        }
        frame += "##\n";
    }
    frame += std::string(WIDTH * 2 + 4, '#') + "\n";
    frame += label + "   Score: " + std::to_string(g.score) + "\x1b[K\n";
    std::cout << frame << std::flush;
}

// ---------------------------------------------------------------------------
// Bot 1: greedy. Step towards the food, never straight into a wall or itself.

Point greedy(const Game& g) {
    Point best = g.dir;
    int bestDist = 1 << 30;
    for (Point d : DIRS) {
        Point p = g.snake.front() + d;
        if (g.blocked(p)) continue;
        if (distance(p, g.food) < bestDist) {
            bestDist = distance(p, g.food);
            best = d;
        }
    }
    return best;
}

// ---------------------------------------------------------------------------
// Bot 2: breadth-first search. Find the shortest path to the food around the body.

// Shortest path from `from` to `to`. The body is a wall, except its tail,
// which will have moved away by the time we get there.
// Returns the cells to step on (without `from`), or an empty path.
std::vector<Point> bfs(const std::deque<Point>& body, Point from, Point to) {
    auto id = [](Point p) { return p.y * WIDTH + p.x; };
    std::vector<bool> wall(WIDTH * HEIGHT, false);
    for (size_t i = 0; i + 1 < body.size(); ++i) wall[id(body[i])] = true;

    std::vector<int> cameFrom(WIDTH * HEIGHT, -1);
    std::queue<Point> queue;
    queue.push(from);
    cameFrom[id(from)] = id(from);

    while (!queue.empty()) {
        Point p = queue.front();
        queue.pop();
        if (p == to) {
            std::vector<Point> path;
            for (Point c = to; c != from; c = {cameFrom[id(c)] % WIDTH, cameFrom[id(c)] / WIDTH}) {
                path.push_back(c);
            }
            std::reverse(path.begin(), path.end());
            return path;
        }
        for (Point d : DIRS) {
            Point n = p + d;
            if (!inside(n) || wall[id(n)] || cameFrom[id(n)] != -1) continue;
            cameFrom[id(n)] = id(p);
            queue.push(n);
        }
    }
    return {};
}

Point pathfinder(const Game& g) {
    auto path = bfs(g.snake, g.snake.front(), g.food);
    if (path.empty()) return greedy(g);
    return path[0] - g.snake.front();
}

// ---------------------------------------------------------------------------
// Bot 3: safe pathfinder. Only take a path if we can still reach our tail afterwards.

// Move a copy of the snake along the path. Can it still reach its own tail?
bool canReachTail(std::deque<Point> body, const std::vector<Point>& path, bool eatsAtEnd) {
    for (size_t i = 0; i < path.size(); ++i) {
        body.push_front(path[i]);
        bool eating = eatsAtEnd && i + 1 == path.size();
        if (!eating) body.pop_back();
    }
    return !bfs(body, body.front(), body.back()).empty();
}

Point safePathfinder(const Game& g) {
    Point head = g.snake.front();
    auto path = bfs(g.snake, head, g.food);
    if (!path.empty() && canReachTail(g.snake, path, true)) {
        return path[0] - head;
    }
    // No safe path to the food yet. Stall: chase our tail, staying far from the food.
    Point best = greedy(g);
    int bestDist = -1;
    for (Point d : DIRS) {
        Point p = head + d;
        if (g.blocked(p) || p == g.food) continue;
        if (!canReachTail(g.snake, {p}, false)) continue;
        if (distance(p, g.food) > bestDist) {
            bestDist = distance(p, g.food);
            best = d;
        }
    }
    return best;
}

// ---------------------------------------------------------------------------
using Bot = std::function<Point(const Game&)>;

// Play one game on screen. Returns false if the user pressed Q.
bool watch(Game& g, const Bot& bot, const std::string& label, Terminal& term, int delayMs) {
    std::cout << "\x1b[2J";
    while (!g.over) {
        for (int key = term.readKey(); key != -1; key = term.readKey()) {
            if (key == 'q') return false;
        }
        g.step(bot(g));
        draw(g, label);
        std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    return true;
}

int main() {
    Terminal term;
    Game g(std::random_device{}());
    while (watch(g, safePathfinder, "AI: safe BFS", term, 40)) g.reset();
}
