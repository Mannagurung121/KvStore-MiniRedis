#pragma once
#include "Kvstore.h"
#include "threadpool.h"
#include "Persistence.h"
#include "Logger.h"
#include "AuthManager.h"
#include <string>
#include <atomic>

class Server {
public:
    Server(int port, KVStore& store);
    void start();

private:
    int port;
    KVStore& kvStore;
    ThreadPool threadPool;
    Persistence persistence;
    Logger logger;
    AuthManager authManager;
    std::atomic<int> clientCounter{0};

    void handleClient(int clientSocket);
    std::string processCommand(const std::string& command);
};