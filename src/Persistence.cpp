#include "Persistence.h"
#include <iostream>
#include <fstream>
#include <sstream>

Persistence::Persistence(const std::string& filePath, KVStore& store)
    : filePath(filePath), kvStore(store) {
    
    
    logFile.open(filePath, std::ios::app);
    
    if (!logFile.is_open()) {
        std::cout << "ERROR: Log file facing error\n";
    }
}

void Persistence::log(const std::string& command) {
    if (logFile.is_open()) {
        logFile << command << "\n";
        logFile.flush(); // write on disk
    }
}

void Persistence::restore() {
    std::ifstream readFile(filePath);
    
    if (!readFile.is_open()) {
        std::cout << "No existing data found — fresh start\n";
        return;
    }
    
    std::string line;
    int count = 0;
    
    while (std::getline(readFile, line)) {
        if (line.empty()) continue;
        
        std::istringstream iss(line);
        std::string cmd, key, value;
        iss >> cmd >> key >> value;
        
        if (cmd == "SET") {
            kvStore.set(key, value);
            count++;
        } else if (cmd == "DEL") {
            kvStore.del(key);
            count--;
        } else if (cmd == "CLEAR") {
            kvStore.clear();
            count = 0; // ← ye fix karo
        }
    }
    
    std::cout << "Restored " << count << " keys from disk\n";
}