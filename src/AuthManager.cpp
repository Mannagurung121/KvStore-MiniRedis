#include "AuthManager.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <functional>

AuthManager::AuthManager(const std::string& filePath) : filePath(filePath) {
    loadUsers();
}

std::string AuthManager::hashPassword(const std::string& password) {
    std::hash<std::string> hasher;
    return std::to_string(hasher(password));
}

void AuthManager::loadUsers() {
    std::ifstream file(filePath);
    if (!file.is_open()) return;

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string username, hashedPass;
        if (iss >> username >> hashedPass) {
            users[username] = hashedPass;
        }
    }
    std::cout << "Loaded " << users.size() << " users\n";
}

void AuthManager::saveUsers() {
    std::ofstream file(filePath, std::ios::trunc);
    for (auto& pair : users) {
        file << pair.first << " " << pair.second << "\n";
    }
    file.flush();
}

bool AuthManager::userExists(const std::string& username) {
    std::lock_guard<std::mutex> lock(mtx);
    return users.count(username) > 0;
}

bool AuthManager::registerUser(const std::string& username, const std::string& password) {
    std::lock_guard<std::mutex> lock(mtx);
    if (users.count(username) > 0) return false;
    users[username] = hashPassword(password);
    saveUsers();
    return true;
}

bool AuthManager::loginUser(const std::string& username, const std::string& password) {
    std::lock_guard<std::mutex> lock(mtx);
    auto it = users.find(username);
    if (it == users.end()) return false;
    return it->second == hashPassword(password);
}