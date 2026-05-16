#include "server.h"
#include <iostream>
#include <sstream>
#include <vector>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

Server::Server(int port, KVStore& store)
    : port(port), kvStore(store), threadPool(6),
      persistence("data.log", store),
      logger("server.log"),
      authManager("users.db") {
    persistence.restore();
}

std::vector<std::string> parseCommand(const std::string &input)
{
    std::vector<std::string> tokens;
    std::istringstream iss(input);
    std::string token;
    while (iss >> token)
        tokens.push_back(token);
    return tokens;
}

std::string Server::processCommand(const std::string &input)
{
    auto tokens = parseCommand(input);

    if (tokens.empty())
        return "ERROR: Empty command\n";

    std::string cmd = tokens[0];

    if (cmd == "SET")
    {
        if (tokens.size() < 3)
            return "ERROR: SET key value\n";
        kvStore.set(tokens[1], tokens[2]);
        persistence.log("SET " + tokens[1] + " " + tokens[2]);
        return "OK\n";
    }

    if (cmd == "GET")
    {
        if (tokens.size() < 2)
            return "ERROR: GET key\n";
        auto val = kvStore.get(tokens[1]);
        return val ? (*val + "\n") : "(nil)\n";
    }

    if (cmd == "DEL")
    {
        if (tokens.size() < 2)
            return "ERROR: DEL key\n";
        bool deleted = kvStore.del(tokens[1]);
        if (deleted)
            persistence.log("DEL " + tokens[1]);
        return deleted ? "OK\n" : "(nil)\n";
    }

    if (cmd == "EXISTS")
    {
        if (tokens.size() < 2)
            return "ERROR: EXISTS key\n";
        return kvStore.exists(tokens[1]) ? "1\n" : "0\n";
    }

    if (cmd == "CLEAR")
    {
        kvStore.clear();
        persistence.log("CLEAR");
        return "OK\n";
    }

    return "ERROR: Unknown command\n";
}

void Server::handleClient(int clientSocket) {
    char buffer[1024];

    int clientId = ++clientCounter;
    std::string cid = "[Client-" + std::to_string(clientId) + "] ";

    // Welcome
    std::string welcome = "Welcome to KVStore\nType REGISTER <username> <password> or LOGIN <username> <password>\n> ";
    send(clientSocket, welcome.c_str(), welcome.size(), 0);

    bool authenticated = false;
    std::string currentUser = "";

    // Auth loop
    while (!authenticated) {
        memset(buffer, 0, sizeof(buffer));
        int bytesRead = recv(clientSocket, buffer, sizeof(buffer), 0);
        if (bytesRead <= 0) {
            close(clientSocket);
            return;
        }

        std::string input(buffer);
        input.erase(input.find_last_not_of("\r\n ") + 1);

        std::istringstream iss(input);
        std::string cmd, username, password;
        iss >> cmd >> username >> password;

        if (cmd == "REGISTER") {
            if (username.empty() || password.empty()) {
                std::string err = "ERROR: REGISTER <username> <password>\n> ";
                send(clientSocket, err.c_str(), err.size(), 0);
                continue;
            }
            if (authManager.registerUser(username, password)) {
                std::string ok = "Account created! Now LOGIN " + username + " <password>\n> ";
                send(clientSocket, ok.c_str(), ok.size(), 0);
                logger.log(cid + "New user registered: " + username);
            } else {
                std::string err = "ERROR: Username already exists\n> ";
                send(clientSocket, err.c_str(), err.size(), 0);
            }

        } else if (cmd == "LOGIN") {
            if (username.empty() || password.empty()) {
                std::string err = "ERROR: LOGIN <username> <password>\n> ";
                send(clientSocket, err.c_str(), err.size(), 0);
                continue;
            }
            if (authManager.loginUser(username, password)) {
                authenticated = true;
                currentUser = username;
                std::string ok = "Welcome " + username + "!\n> ";
                send(clientSocket, ok.c_str(), ok.size(), 0);
                logger.log(cid + "User logged in: " + username);
            } else {
                std::string err = "ERROR: Wrong username or password\n> ";
                send(clientSocket, err.c_str(), err.size(), 0);
            }

        } else {
            std::string err = "ERROR: Please REGISTER or LOGIN first\n> ";
            send(clientSocket, err.c_str(), err.size(), 0);
        }
    }

    // Authenticated — 
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int bytesRead = recv(clientSocket, buffer, sizeof(buffer), 0);

        if (bytesRead <= 0) {
            logger.log(cid + "[" + currentUser + "] disconnected");
            break;
        }

        std::string command(buffer);
        command.erase(command.find_last_not_of("\r\n") + 1);

        std::string response = processCommand(command);
        logger.log(cid + "[" + currentUser + "] " + command + " → " + response.substr(0, response.find('\n')));

        response += "> ";
        send(clientSocket, response.c_str(), response.size(), 0);
    }

    close(clientSocket);
}
void Server::start()
{
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);

    bind(serverSocket, (sockaddr *)&serverAddr, sizeof(serverAddr));
    listen(serverSocket, 10);

    std::cout << "KVStore Server running on port " << port << "\n";
    std::cout << "Connect: telnet localhost " << port << "\n\n";

    while (true)
    {
        sockaddr_in clientAddr;
        socklen_t clientLen = sizeof(clientAddr);
        int clientSocket = accept(serverSocket, (sockaddr *)&clientAddr, &clientLen);

        std::cout << "New client connected!\n";

        threadPool.enqueue([this, clientSocket]()
                           { handleClient(clientSocket); });
    }

    close(serverSocket);
}