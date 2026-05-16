#pragma once
#include <string>
#include <unordered_map>
#include <mutex>
#include <fstream>

class AuthManager {
public:
    AuthManager(const std::string& filePath);
    bool registerUser(const std::string& username, const std::string& password);
    bool loginUser(const std::string& username, const std::string& password);
    bool userExists(const std::string& username);

private:
    std::unordered_map<std::string, std::string> users;
    std::mutex mtx;
    std::string filePath;
    void loadUsers();
    void saveUsers();
    std::string hashPassword(const std::string& password);
};