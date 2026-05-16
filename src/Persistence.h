#pragma once
#include <string>
#include <fstream>
#include "Kvstore.h"

class Persistence {
public:
    Persistence(const std::string& filePath, KVStore& store);
    
    void log(const std::string& command);
    void restore();

private:
    std::string filePath;
    KVStore& kvStore;
    std::ofstream logFile;
};