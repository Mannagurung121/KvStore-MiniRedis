#include <iostream>
#include <string>
#include <thread>
#include <sstream>
#include <vector>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include "Kvstore.h"
#include "threadpool.h"
#include "Persistence.h"
#include "Logger.h"

std::vector<std::string> parseCommand(const std::string& input) {
    std::vector<std::string> tokens;
    std::istringstream iss(input);
    std::string token;
    while (iss >> token) tokens.push_back(token);
    return tokens;
}

std::string processCommand(const std::string& input, KVStore& kvStore,
                           Persistence& persistence) {
    auto tokens = parseCommand(input);
    if (tokens.empty()) return "ERROR: Empty command\n";
    
    std::string cmd = tokens[0];
    
    if (cmd == "SET") {
        if (tokens.size() < 3) return "ERROR: SET key value\n";
        kvStore.set(tokens[1], tokens[2]);
        persistence.log("SET " + tokens[1] + " " + tokens[2]);
        return "OK\n";
    }
    if (cmd == "GET") {
        if (tokens.size() < 2) return "ERROR: GET key\n";
        auto val = kvStore.get(tokens[1]);
        return val ? (*val + "\n") : "(nil)\n";
    }
    if (cmd == "DEL") {
        if (tokens.size() < 2) return "ERROR: DEL key\n";
        bool deleted = kvStore.del(tokens[1]);
        if (deleted) persistence.log("DEL " + tokens[1]);
        return deleted ? "OK\n" : "(nil)\n";
    }
    if (cmd == "EXISTS") {
        if (tokens.size() < 2) return "ERROR: EXISTS key\n";
        return kvStore.exists(tokens[1]) ? "1\n" : "0\n";
    }
    if (cmd == "CLEAR") {
        kvStore.clear();
        persistence.log("CLEAR");
        return "OK\n";
    }
    return "ERROR: Unknown command\n";
}

void handleClient(int clientSocket, KVStore& kvStore, Persistence& persistence,
                  Logger& logger) {
    char buffer[1024];
    logger.log("Connection received");
    
    std::string welcome = "Follower Server v1.0\n> ";
    send(clientSocket, welcome.c_str(), welcome.size(), 0);
    
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int bytesRead = recv(clientSocket, buffer, sizeof(buffer), 0);
        if (bytesRead <= 0) break;
        
        std::string command(buffer);
        command.erase(command.find_last_not_of("\r\n") + 1);
        
        std::string response = processCommand(command, kvStore, persistence);
        logger.log("[Replicated] " + command);
        
        response += "> ";
        send(clientSocket, response.c_str(), response.size(), 0);
    }
    close(clientSocket);
}

int main() {
    KVStore store;
    Persistence persistence("follower_data.log", store);
    Logger logger("follower.log");
    ThreadPool pool(6);
    
    persistence.restore();
    
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(8081);
    
    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));
    listen(serverSocket, 10);
    
    std::cout << "Follower running on port 8081\n";
    std::cout << "Connect: nc localhost 8081\n\n";
    
    while (true) {
        sockaddr_in clientAddr;
        socklen_t clientLen = sizeof(clientAddr);
        int clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientLen);
        
        pool.enqueue([clientSocket, &store, &persistence, &logger]() {
            handleClient(clientSocket, store, persistence, logger);
        });
    }
    
    close(serverSocket);
    return 0;
}