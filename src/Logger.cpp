#include "Logger.h"
#include <iostream>
#include <chrono>
#include <ctime>

Logger::Logger(const std::string& filePath) {
    logFile.open(filePath, std::ios::app);
    if (!logFile.is_open()) {
        std::cout << "ERROR: Log file open nahi hua\n";
    }
}

std::string Logger::getCurrentTime() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::string timeStr = std::ctime(&t);
    timeStr.erase(timeStr.find_last_not_of("\n") + 1);
    return timeStr;
}

void Logger::log(const std::string& message) {
    std::lock_guard<std::mutex> lock(mtx);
    std::string entry = "[" + getCurrentTime() + "] " + message;
    
    // Terminal pe bhi dikhao
    std::cout << entry << "\n";
    
    // File mein bhi likho
    if (logFile.is_open()) {
        logFile << entry << "\n";
        logFile.flush();
    }
}