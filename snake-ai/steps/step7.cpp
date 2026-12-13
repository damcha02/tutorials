#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <functional>
#include <iomanip>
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
// Bot 4: Q-learning. Nobody tells it the rules. It learns from rewards.

Point turnRight(Point d) { return {-d.y, d.x}; }
Point turnLeft(Point d) { return {d.y, -d.x}; }

// Actions are relative to where the snake is heading: 0 straight, 1 right, 2 left.
Point actionToDir(Point dir, int action) {
    if (action == 1) return turnRight(dir);
    if (action == 2) return turnLeft(dir);
    return dir;
}

// What the AI sees: 11 yes/no facts, packed into one number from 0 to 2047.
int observe(const Game& g) {
    Point head = g.snake.front();
    bool facts[11] = {
        g.blocked(head + g.dir),             // danger straight ahead
        g.blocked(head + turnRight(g.dir)),  // danger to the right
        g.blocked(head + turnLeft(g.dir)),   // danger to the left
        g.dir == DIRS[0], g.dir == DIRS[1],  // heading up, right,
        g.dir == DIRS[2], g.dir == DIRS[3],  // down, left
        g.food.y < head.y, g.food.x > head.x,  // food is up, right,
        g.food.y > head.y, g.food.x < head.x,  // down, left
    };
    int state = 0;
    for (int i = 0; i < 11; ++i) state |= facts[i] << i;
    return state;
}

// The eyes of a learner: turn the board into one state number.
using Eyes = int (*)(const Game&);

struct QLearner {
    Eyes observe;
    std::vector<std::array<double, 3>> q;  // one row of 3 values per state
    double learningRate = 0.1;
    double discount = 0.9;
    double epsilon = 1.0;  // chance of a random move, to explore
    double hint = 0.1;     // small reward for stepping towards the food
    std::mt19937 rng{7};

    QLearner(Eyes eyes, int states) : observe(eyes), q(states, {0, 0, 0}) {}

    int bestAction(int s) const {
        return static_cast<int>(std::max_element(q[s].begin(), q[s].end()) - q[s].begin());
    }

    int chooseAction(int s) {
        if (std::uniform_real_distribution<double>(0, 1)(rng) < epsilon) {
            return std::uniform_int_distribution<int>(0, 2)(rng);
        }
        return bestAction(s);
    }

    void learn(int s, int action, double reward, int next, bool done) {
        double future = done ? 0 : *std::max_element(q[next].begin(), q[next].end());
        double target = reward + discount * future;
        q[s][action] += learningRate * (target - q[s][action]);
    }
};

// One step of a training game: look, act, get a reward, learn from it.
void trainStep(Game& g, QLearner& ai) {
    int s = ai.observe(g);
    int action = ai.chooseAction(s);
    int scoreBefore = g.score;
    int distBefore = distance(g.snake.front(), g.food);
    g.step(actionToDir(g.dir, action));

    double reward;
    if (g.over) reward = -10;
    else if (g.score > scoreBefore) reward = 10;
    else reward = distance(g.snake.front(), g.food) < distBefore ? ai.hint : -ai.hint;
    ai.learn(s, action, reward, g.over ? 0 : ai.observe(g), g.over);
}

// ---------------------------------------------------------------------------
// Bot 5: Q-learning with better eyes. Same learning, but it can see how much room it has.

// What the snake would find if it moved in direction d.
struct Look {
    bool dead = false;  // that move kills us
    bool eats = false;  // that move eats the food
    int room = 0;       // empty cells we could still reach from there
    bool tail = false;  // could we still reach our own tail from there?
    int length = 0;     // how long the snake would be
};

Look look(const Game& g, Point d) {
    Look r;
    Point head = g.snake.front() + d;
    if (g.blocked(head)) {
        r.dead = true;
        return r;
    }
    r.eats = head == g.food;

    // After the move, the body is the new head plus the old body,
    // minus the old tail (unless we ate). Its last cell is the new tail.
    int kept = r.eats ? static_cast<int>(g.snake.size()) : static_cast<int>(g.snake.size()) - 1;
    r.length = kept + 1;
    Point tail = g.snake[kept - 1];

    // Flood fill from the new head. The tail is not a wall: it moves on the next tick.
    auto id = [](Point p) { return p.y * WIDTH + p.x; };
    std::vector<bool> seen(WIDTH * HEIGHT, false);
    seen[id(head)] = true;
    for (int i = 0; i + 1 < kept; ++i) seen[id(g.snake[i])] = true;

    std::vector<Point> todo = {head};
    while (!todo.empty()) {
        Point p = todo.back();
        todo.pop_back();
        for (Point dir : DIRS) {
            Point n = p + dir;
            if (!inside(n) || seen[id(n)]) continue;
            seen[id(n)] = true;
            ++r.room;
            if (n == tail) r.tail = true;
            todo.push_back(n);
        }
    }
    return r;
}

// The new eyes: for each move (straight, right, left), is it deadly, a trap,
// roomy, or can we still reach our tail? Plus where the food is. 4*4*4*9 = 576 states.
int observeRoom(const Game& g) {
    int state = 0;
    for (int action = 0; action < 3; ++action) {
        Look l = look(g, actionToDir(g.dir, action));
        int seen = l.dead ? 0 : l.tail ? 3 : l.room >= l.length ? 2 : 1;
        state = state * 4 + seen;
    }
    // Where is the food, relative to where we're heading? Ahead/level/behind, right/level/left.
    Point f = g.food - g.snake.front();
    Point right = turnRight(g.dir);
    int ahead = f.x * g.dir.x + f.y * g.dir.y;
    int side = f.x * right.x + f.y * right.y;
    auto sign = [](int v) { return v > 0 ? 0 : v == 0 ? 1 : 2; };
    return state * 9 + sign(ahead) * 3 + sign(side);
}

// ---------------------------------------------------------------------------
// Bot 6: deep Q-learning. A small neural network replaces the table.

// Sharper eyes: walk outwards from the new head one step per tick. A body cell
// counts as free if we can only get there after that piece of body has moved away.
struct Reach {
    bool dead = false;
    bool eats = false;
    int length = 0;     // how long the snake would be
    int room = 0;       // cells we could still get to, in time
    int foodSteps = -1;  // how many steps to the food, or -1 if we can't get there
};

Reach reach(const Game& g, Point d) {
    Reach r;
    Point head = g.snake.front() + d;
    if (g.blocked(head)) {
        r.dead = true;
        return r;
    }
    r.eats = head == g.food;
    int kept = r.eats ? static_cast<int>(g.snake.size()) : static_cast<int>(g.snake.size()) - 1;
    r.length = kept + 1;

    // freeAt[cell] = the tick at which that cell is empty. Body piece i (counting from the
    // new head) leaves after length - i ticks. Everything else is free from the start.
    auto id = [](Point p) { return p.y * WIDTH + p.x; };
    std::vector<int> freeAt(WIDTH * HEIGHT, 0), steps(WIDTH * HEIGHT, -1);
    freeAt[id(head)] = WIDTH * HEIGHT;
    for (int i = 0; i < kept; ++i) freeAt[id(g.snake[i])] = r.length - (i + 1);

    std::vector<Point> queue = {head};
    steps[id(head)] = 0;
    for (size_t k = 0; k < queue.size(); ++k) {
        Point p = queue[k];
        for (Point dir : DIRS) {
            Point n = p + dir;
            if (!inside(n) || steps[id(n)] != -1) continue;
            int t = steps[id(p)] + 1;
            if (t < freeAt[id(n)]) continue;  // still covered by the body when we'd get there
            steps[id(n)] = t;
            ++r.room;
            if (n == g.food) r.foodSteps = t;
            queue.push_back(n);
        }
    }
    return r;
}

// What the network sees: a list of numbers, most between 0 and 1.
constexpr int INPUTS = 22;
using Inputs = std::array<float, INPUTS>;

Inputs observeDeep(const Game& g) {
    Inputs x{};
    int k = 0;
    for (int action = 0; action < 3; ++action) {
        Reach r = reach(g, actionToDir(g.dir, action));
        x[k++] = r.dead;
        x[k++] = r.eats;
        x[k++] = static_cast<float>(r.room) / (WIDTH * HEIGHT);
        x[k++] = !r.dead && r.room >= r.length;
    }
    Point head = g.snake.front();
    Point right = turnRight(g.dir);
    auto ahead = [&](Point p) { return static_cast<float>((p - head).x * g.dir.x + (p - head).y * g.dir.y); };
    auto side = [&](Point p) { return static_cast<float>((p - head).x * right.x + (p - head).y * right.y); };
    x[k++] = ahead(g.food) / WIDTH;
    x[k++] = side(g.food) / WIDTH;
    x[k++] = ahead(g.food) > 0;
    x[k++] = ahead(g.food) < 0;
    x[k++] = side(g.food) > 0;
    x[k++] = side(g.food) < 0;
    x[k++] = ahead(g.snake.back()) / WIDTH;
    x[k++] = side(g.snake.back()) / WIDTH;
    x[k++] = static_cast<float>(g.snake.size()) / (WIDTH * HEIGHT);
    x[k++] = static_cast<float>(g.hunger) / (WIDTH * HEIGHT * 2);
    return x;
}

// One layer of the network: every output is a weighted sum of all inputs, plus a bias.
template <int In, int Out>
struct Layer {
    std::array<float, In * Out> w{};  // w[i * Out + o] connects input i to output o
    std::array<float, Out> b{};
    std::array<float, In * Out> gw{};  // gradients, added up over a batch
    std::array<float, Out> gb{};
    std::array<float, In * Out> mw{}, vw{};  // Adam's running averages
    std::array<float, Out> mb{}, vb{};

    void init(std::mt19937& rng) {
        std::normal_distribution<float> random(0, std::sqrt(2.0f / In));
        for (float& weight : w) weight = random(rng);
    }

    std::array<float, Out> forward(const std::array<float, In>& x) const {
        std::array<float, Out> y = b;
        for (int i = 0; i < In; ++i) {
            for (int o = 0; o < Out; ++o) y[o] += x[i] * w[i * Out + o];
        }
        return y;
    }

    // Backpropagation. Given how the loss changes with each output (dy),
    // add up the weight gradients and return how the loss changes with each input.
    std::array<float, In> backward(const std::array<float, In>& x, const std::array<float, Out>& dy) {
        for (int o = 0; o < Out; ++o) gb[o] += dy[o];
        std::array<float, In> dx{};
        for (int i = 0; i < In; ++i) {
            for (int o = 0; o < Out; ++o) gw[i * Out + o] += x[i] * dy[o];
            for (int o = 0; o < Out; ++o) dx[i] += w[i * Out + o] * dy[o];
        }
        return dx;
    }

    // Adam: step every weight against its gradient, scaled by how noisy that gradient has been.
    void update(float learningRate, int t, int batch) {
        const float b1 = 0.9f, b2 = 0.999f;
        float c1 = 1 - std::pow(b1, t), c2 = 1 - std::pow(b2, t);
        auto adam = [&](float& p, float& g, float& m, float& v) {
            g /= batch;
            m = b1 * m + (1 - b1) * g;
            v = b2 * v + (1 - b2) * g * g;
            p -= learningRate * (m / c1) / (std::sqrt(v / c2) + 1e-8f);
            g = 0;
        };
        for (int k = 0; k < In * Out; ++k) adam(w[k], gw[k], mw[k], vw[k]);
        for (int k = 0; k < Out; ++k) adam(b[k], gb[k], mb[k], vb[k]);
    }
};

template <size_t N>
std::array<float, N> relu(std::array<float, N> x) {
    for (float& v : x) v = std::max(v, 0.0f);
    return x;
}

constexpr int HIDDEN = 64;

// 22 inputs -> 64 -> 64 -> 3 outputs: how good each move (straight, right, left) looks.
struct Net {
    Layer<INPUTS, HIDDEN> l1;
    Layer<HIDDEN, HIDDEN> l2;
    Layer<HIDDEN, 3> l3;
    int t = 0;  // number of updates so far

    explicit Net(unsigned seed) {
        std::mt19937 rng(seed);
        l1.init(rng);
        l2.init(rng);
        l3.init(rng);
    }

    std::array<float, 3> predict(const Inputs& x) const { return l3.forward(relu(l2.forward(relu(l1.forward(x))))); }

    // One training example: nudge the value of `action` towards `target`.
    void learn(const Inputs& x, int action, float target) {
        auto h1 = relu(l1.forward(x));
        auto h2 = relu(l2.forward(h1));
        auto q = l3.forward(h2);
        std::array<float, 3> dq{};
        dq[action] = std::clamp(q[action] - target, -1.0f, 1.0f);  // Huber loss: errors count at most 1
        auto d2 = l3.backward(h2, dq);
        for (int i = 0; i < HIDDEN; ++i) d2[i] *= h2[i] > 0;  // ReLU only passes gradient where it was active
        auto d1 = l2.backward(h1, d2);
        for (int i = 0; i < HIDDEN; ++i) d1[i] *= h1[i] > 0;
        l1.backward(x, d1);
    }

    void update(float learningRate, int batch) {
        ++t;
        l1.update(learningRate, t, batch);
        l2.update(learningRate, t, batch);
        l3.update(learningRate, t, batch);
    }

    bool save(const std::string& path) const {
        std::ofstream f(path, std::ios::binary);
        auto put = [&](const auto& a) { f.write(reinterpret_cast<const char*>(a.data()), sizeof(a)); };
        put(l1.w), put(l1.b), put(l2.w), put(l2.b), put(l3.w), put(l3.b);
        return static_cast<bool>(f);
    }

    bool load(const std::string& path) {
        std::ifstream f(path, std::ios::binary);
        auto get = [&](auto& a) { f.read(reinterpret_cast<char*>(a.data()), sizeof(a)); };
        get(l1.w), get(l1.b), get(l2.w), get(l2.b), get(l3.w), get(l3.b);
        return static_cast<bool>(f);
    }
};

int bestOf(const std::array<float, 3>& q) { return static_cast<int>(std::max_element(q.begin(), q.end()) - q.begin()); }

// One move the AI made, kept to learn from later.
struct Memory {
    Inputs state;
    int action;
    float reward;
    Inputs next;
    bool done;
};

struct DeepQLearner {
    Net net;
    Net target;  // a frozen copy of net, to compute stable targets
    std::vector<Memory> memory;
    size_t memoryPos = 0;
    std::mt19937 rng;
    float epsilon = 1.0f;

    // Settings
    float discount = 0.995f;
    float learningRate = 5e-4f;
    size_t memorySize = 100000;
    int batch = 64;
    int learnEvery = 8;     // moves between training batches
    int syncEvery = 2000;   // moves between copies of net into target
    float foodReward = 1, deathReward = -2;

    // The seed picks the starting weights and the random moves. Different seeds
    // learn differently: over 9 seeds the average score ranged from 119 to 176.
    explicit DeepQLearner(unsigned seed) : net(seed), target(seed), rng(seed + 100) {}

    int chooseAction(const Inputs& x) {
        if (std::uniform_real_distribution<float>(0, 1)(rng) < epsilon) {
            return std::uniform_int_distribution<int>(0, 2)(rng);
        }
        return bestOf(net.predict(x));
    }

    void remember(const Memory& m) {
        if (memory.size() < memorySize) memory.push_back(m);
        else memory[memoryPos] = m;
        memoryPos = (memoryPos + 1) % memorySize;
    }

    // Learn from a random batch of old moves (experience replay).
    void replay() {
        std::uniform_int_distribution<size_t> pick(0, memory.size() - 1);
        for (int k = 0; k < batch; ++k) {
            const Memory& m = memory[pick(rng)];
            float y = m.reward;
            if (!m.done) {
                // Double DQN: net picks the next move, target says how good it is.
                int next = bestOf(net.predict(m.next));
                y += discount * target.predict(m.next)[next];
            }
            net.learn(m.state, m.action, y);
        }
        net.update(learningRate, batch);
    }
};

// Train for `moves` moves. Calls onGame(game number, score) after every game.
void trainDeep(DeepQLearner& ai, long moves, const std::function<void(int, int)>& onGame) {
    Game g(123);
    Inputs x = observeDeep(g);
    int games = 0;
    for (long move = 0; move < moves; ++move) {
        // Explore a lot at first, then less and less: from 100% down to 1% over the first 20%.
        ai.epsilon = std::max(0.01f, 1.0f - move / (0.2f * moves));
        int action = ai.chooseAction(x);
        int scoreBefore = g.score;
        g.step(actionToDir(g.dir, action));

        Memory m{x, action, 0, x, g.over};
        if (g.over && static_cast<int>(g.snake.size()) < WIDTH * HEIGHT) m.reward = ai.deathReward;
        else if (g.score > scoreBefore) m.reward = ai.foodReward;
        if (!g.over) m.next = observeDeep(g);
        ai.remember(m);

        if (g.over) {
            onGame(++games, g.score);
            g.reset();
            x = observeDeep(g);
        } else {
            x = m.next;
        }
        if (ai.memory.size() >= 5000 && move % ai.learnEvery == 0) ai.replay();
        if (move % ai.syncEvery == 0) ai.target = ai.net;
    }
}

// ---------------------------------------------------------------------------
// Delays between moves, in milliseconds, from slowest to fastest. + and - step through them.
const std::vector<int> DELAYS = {320, 160, 80, 40, 20, 10, 5, 2, 1};

// Read the keys pressed since the last move. Returns false if the user pressed Q.
bool readKeys(Terminal& term, int& delayMs) {
    for (int key = term.readKey(); key != -1; key = term.readKey()) {
        if (key == 'q') return false;
        auto it = std::find(DELAYS.begin(), DELAYS.end(), delayMs);
        if ((key == '+' || key == '=') && it + 1 < DELAYS.end()) delayMs = *(it + 1);
        if (key == '-' && it != DELAYS.begin()) delayMs = *(it - 1);
    }
    return true;
}

std::string speedText(int delayMs) { return "   Speed: " + std::to_string(1000 / delayMs) + " moves/s (+/-)"; }

using Bot = std::function<Point(const Game&)>;

// Play one game on screen. Returns false if the user pressed Q.
bool watch(Game& g, const Bot& bot, const std::string& label, Terminal& term, int& delayMs) {
    std::cout << "\x1b[2J";
    while (!g.over) {
        if (!readKeys(term, delayMs)) return false;
        g.step(bot(g));
        draw(g, label + speedText(delayMs));
        std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    return true;
}

// Train a table learner for a number of games.
void train(QLearner& ai, int games, const std::string& name) {
    std::cout << "Training " << name << " on " << games << " games..." << std::endl;
    Game g(123);
    for (int i = 1; i <= games; ++i) {
        ai.epsilon = std::max(0.0, 1.0 - i / (0.5 * games));
        g.reset();
        while (!g.over) trainStep(g, ai);
    }
    ai.epsilon = 0;
}

// Load the trained network, or train one and save it.
void loadOrTrain(DeepQLearner& ai, const std::string& weightsFile, bool retrain) {
    if (!retrain && ai.net.load(weightsFile)) return;
    std::cout << "Training the deep Q-learner on 500000 moves (about a minute)...\n";
    long total = 0;
    trainDeep(ai, 500000, [&total](int game, int score) {
        total += score;
        if (game % 250 == 0) {
            double avg = total / 250.0;
            std::cout << "  game " << std::setw(5) << game << "   avg score " << std::fixed << std::setprecision(1)
                      << std::setw(6) << avg << "  " << std::string(static_cast<int>(avg / 2), '#') << std::endl;
            total = 0;
        }
    });
    ai.net.save(weightsFile);
    std::cout << "Saved the trained network to " << weightsFile << "\n";
}

// Play the same games with every bot, and count how each game ended.
void showdown(const std::vector<std::pair<std::string, Bot>>& bots, int games) {
    std::cout << "\n  " << games << " games each, same food for every bot\n\n";
    std::cout << "  bot                  avg score   best   crashed   starved   full board\n";
    std::cout << "  -------------------  ---------   ----   -------   -------   ----------\n";
    for (const auto& [name, bot] : bots) {
        Game g(1);
        long total = 0;
        int best = 0, crashed = 0, starved = 0, full = 0;
        for (int i = 0; i < games; ++i) {
            g.rng.seed(1000 + i);
            g.reset();
            while (!g.over) g.step(bot(g));
            total += g.score;
            best = std::max(best, g.score);
            if (static_cast<int>(g.snake.size()) == WIDTH * HEIGHT) ++full;
            else if (g.hunger > WIDTH * HEIGHT * 2) ++starved;
            else ++crashed;
        }
        std::cout << "  " << std::left << std::setw(19) << name << std::right << std::fixed << std::setprecision(1)
                  << std::setw(11) << static_cast<double>(total) / games << std::setw(7) << best << std::setw(10)
                  << crashed << std::setw(10) << starved << std::setw(13) << full << std::endl;
    }
    std::cout << "\n  (a perfect game is " << WIDTH * HEIGHT - 3 << ")\n";
}

int main(int argc, char** argv) {
    std::string mode = argc > 1 ? argv[1] : "showdown";
    const std::string weightsFile = "snake.weights";

    QLearner simple(observe, 2048);
    QLearner room(observeRoom, 576);
    room.discount = 0.95;
    room.hint = 0;
    DeepQLearner deep(2);

    Bot simpleBot = [&simple](const Game& g) { return actionToDir(g.dir, simple.bestAction(simple.observe(g))); };
    Bot roomBot = [&room](const Game& g) { return actionToDir(g.dir, room.bestAction(room.observe(g))); };
    Bot deepBot = [&deep](const Game& g) { return actionToDir(g.dir, bestOf(deep.net.predict(observeDeep(g)))); };

    if (mode == "showdown") {
        train(simple, 5000, "Q-learning");
        train(room, 5000, "Q-learning + room");
        loadOrTrain(deep, weightsFile, false);
        showdown({{"greedy", greedy},
                  {"BFS", pathfinder},
                  {"safe BFS", safePathfinder},
                  {"Q-learning", simpleBot},
                  {"Q-learning + room", roomBot},
                  {"deep Q-learning", deepBot}},
                 1000);
        return 0;
    }

    Bot bot;
    std::string label;
    if (mode == "greedy") bot = greedy, label = "AI: greedy";
    else if (mode == "bfs") bot = pathfinder, label = "AI: BFS";
    else if (mode == "safe") bot = safePathfinder, label = "AI: safe BFS";
    else if (mode == "learn") train(simple, 5000, "Q-learning"), bot = simpleBot, label = "AI: Q-learning";
    else if (mode == "room") train(room, 5000, "Q-learning + room"), bot = roomBot, label = "AI: Q-learning + room";
    else if (mode == "deep" || mode == "train") {
        loadOrTrain(deep, weightsFile, mode == "train");
        bot = deepBot, label = "AI: deep Q-learning";
    } else {
        std::cout << "usage: " << argv[0] << " [greedy|bfs|safe|learn|room|deep|train|showdown]\n";
        return 1;
    }

    Terminal term;
    int delayMs = 40;  // + and - change the speed
    Game g(std::random_device{}());
    while (watch(g, bot, label, term, delayMs)) g.reset();
}
