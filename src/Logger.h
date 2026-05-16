#pragma once
#include <string>
#include <fstream>
#include <mutex>

class Logger {
public:
    Logger(const std::string& filePath);
    void log(const std::string& message);

private:
    std::ofstream logFile;
    std::mutex mtx;
    std::string getCurrentTime();
};