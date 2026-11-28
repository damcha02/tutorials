#include <iostream>
#include <memory>

struct Logger {
    virtual ~Logger() { std::cout << "~Logger\n"; }
};

struct FileLogger : Logger {
    FileLogger() { std::cout << "open file\n"; }
    ~FileLogger() { std::cout << "close file\n"; }
};

int main() {
    std::unique_ptr<Logger> log = std::make_unique<FileLogger>();
}
