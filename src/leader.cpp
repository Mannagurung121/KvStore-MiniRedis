#include <iostream>
#include <string>
#include <thread>
#include <sstream>
#include <vector>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "Kvstore.h"
#include "threadpool.h"
#include "Persistence.h"
#include "Logger.h"

// Follower
void forwardToFollower(const std::string& command) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    
    sockaddr_in followerAddr;
    followerAddr.sin_family = AF_INET;
    followerAddr.sin_port = htons(8081);
    inet_pton(AF_INET, "127.0.0.1", &followerAddr.sin_addr);
    
    if (connect(sock, (sockaddr*)&followerAddr, sizeof(followerAddr)) < 0) {
        std::cout << "[Leader] Follower offline — sirf leader pe save hua\n";
        close(sock);
        return;
    }
    
    // Welcome message consume karo
    char buf[256];
    recv(sock, buf, sizeof(buf), 0);
    
    // Command 
    std::string cmd = command + "\n";
    send(sock, cmd.c_str(), cmd.size(), 0);
    
    // Response 
    memset(buf, 0, sizeof(buf));
    recv(sock, buf, sizeof(buf), 0);
    std::cout << "[Leader→Follower] " << command << " → " << std::string(buf);
    
    close(sock);
}

std::vector<std::string> parseCommand(const std::string& input) {
    std::vector<std::string> tokens;
    std::istringstream iss(input);
    std::string token;
    while (iss >> token) tokens.push_back(token);
    return tokens;
}

std::string processCommand(const std::string& input, KVStore& kvStore,
                           Persistence& persistence, Logger& logger) {
    auto tokens = parseCommand(input);
    if (tokens.empty()) return "ERROR: Empty command\n";
    
    std::string cmd = tokens[0];
    
    if (cmd == "SET") {
        if (tokens.size() < 3) return "ERROR: SET key value\n";
        kvStore.set(tokens[1], tokens[2]);
        persistence.log("SET " + tokens[1] + " " + tokens[2]);
        forwardToFollower("SET " + tokens[1] + " " + tokens[2]);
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
        if (deleted) {
            persistence.log("DEL " + tokens[1]);
            forwardToFollower("DEL " + tokens[1]);
        }
        return deleted ? "OK\n" : "(nil)\n";
    }
    if (cmd == "EXISTS") {
        if (tokens.size() < 2) return "ERROR: EXISTS key\n";
        return kvStore.exists(tokens[1]) ? "1\n" : "0\n";
    }
    if (cmd == "CLEAR") {
        kvStore.clear();
        persistence.log("CLEAR");
        forwardToFollower("CLEAR");
        return "OK\n";
    }
    return "ERROR: Unknown command\n";
}

void handleClient(int clientSocket, KVStore& kvStore,
                  Persistence& persistence, Logger& logger) {
    char buffer[1024];
    logger.log("Client connected");
    
    std::string welcome = "Leader Server v1.0\n> ";
    send(clientSocket, welcome.c_str(), welcome.size(), 0);
    
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int bytesRead = recv(clientSocket, buffer, sizeof(buffer), 0);
        if (bytesRead <= 0) {
            logger.log("Client disconnected");
            break;
        }
        
        std::string command(buffer);
        command.erase(command.find_last_not_of("\r\n") + 1);
        
        std::string response = processCommand(command, kvStore, persistence, logger);
        logger.log(command + " → " + response.substr(0, response.find('\n')));
        
        response += "> ";
        send(clientSocket, response.c_str(), response.size(), 0);
    }
    close(clientSocket);
}

int main() {
    KVStore store;
    Persistence persistence("leader_data.log", store);
    Logger logger("leader.log");
    ThreadPool pool(6);
    
    persistence.restore();
    
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(8080);
    
    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));
    listen(serverSocket, 10);
    
    std::cout << "Leader running on port 8080\n";
    std::cout << "Connect: nc localhost 8080\n\n";
    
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