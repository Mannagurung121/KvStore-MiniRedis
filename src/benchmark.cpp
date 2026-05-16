#include <iostream>
#include <string>
#include <chrono>
#include <functional>
#include <thread>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

int connectToServer() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);
    
    connect(sock, (sockaddr*)&serverAddr, sizeof(serverAddr));
    
    char buf[256];
    recv(sock, buf, sizeof(buf), 0);
    
    return sock;
}

std::string sendCommand(int sock, const std::string& cmd) {
    std::string toSend = cmd + "\n";
    send(sock, toSend.c_str(), toSend.size(), 0);
    
    char buf[256];
    memset(buf, 0, sizeof(buf));
    recv(sock, buf, sizeof(buf), 0);
    return std::string(buf);
}

void runBenchmark(const std::string& name, int operations,
                  std::function<void(int, int)> func) {
    int sock = connectToServer();
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < operations; i++) {
        func(sock, i);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    
    double seconds = std::chrono::duration<double>(end - start).count();
    double opsPerSec = operations / seconds;
    
    std::cout << "Test: " << name << "\n";
    std::cout << "Operations: " << operations << "\n";
    std::cout << "Time: " << seconds << " seconds\n";
    std::cout << "Speed: " << (int)opsPerSec << " ops/sec\n\n";
    
    close(sock);
}

void runParallelBenchmark() {
    std::cout << "Test: Parallel (8 clients simultaneously)\n";
    
    auto start = std::chrono::high_resolution_clock::now();

    // 8 threads — 6 se zyada — Thread Pool test hoga
    std::thread t1([]() {
        int sock = connectToServer();
        for (int i = 0; i < 1000; i++)
            sendCommand(sock, "SET key" + std::to_string(i) + " val");
        close(sock);
    });
    std::thread t2([]() {
        int sock = connectToServer();
        for (int i = 0; i < 1000; i++)
            sendCommand(sock, "SET key" + std::to_string(i+1000) + " val");
        close(sock);
    });
    std::thread t3([]() {
        int sock = connectToServer();
        for (int i = 0; i < 1000; i++)
            sendCommand(sock, "GET key" + std::to_string(i));
        close(sock);
    });
    std::thread t4([]() {
        int sock = connectToServer();
        for (int i = 0; i < 1000; i++)
            sendCommand(sock, "GET key" + std::to_string(i+1000));
        close(sock);
    });
    std::thread t5([]() {
        int sock = connectToServer();
        for (int i = 0; i < 1000; i++)
            sendCommand(sock, "SET city" + std::to_string(i) + " Delhi");
        close(sock);
    });
    std::thread t6([]() {
        int sock = connectToServer();
        for (int i = 0; i < 1000; i++)
            sendCommand(sock, "GET city" + std::to_string(i));
        close(sock);
    });
    std::thread t7([]() {
        int sock = connectToServer();
        for (int i = 0; i < 1000; i++)
            sendCommand(sock, "DEL key" + std::to_string(i));
        close(sock);
    });
    std::thread t8([]() {
        int sock = connectToServer();
        for (int i = 0; i < 1000; i++)
            sendCommand(sock, "EXISTS key" + std::to_string(i));
        close(sock);
    });

    t1.join(); t2.join(); t3.join(); t4.join();
    t5.join(); t6.join(); t7.join(); t8.join();

    auto end = std::chrono::high_resolution_clock::now();
    double seconds = std::chrono::duration<double>(end - start).count();

    std::cout << "Operations: 8000 (8 clients x 1000)\n";
    std::cout << "Time: " << seconds << " seconds\n";
    std::cout << "Speed: " << (int)(8000 / seconds) << " ops/sec\n\n";
}

int main() {
    std::cout << "KVStore Benchmark\n";
    std::cout << "Server: localhost:8080\n\n";
    
    runBenchmark("SET Operations", 10000, [](int sock, int i) {
        std::string cmd = "SET key" + std::to_string(i) +
                          " value" + std::to_string(i);
        sendCommand(sock, cmd);
    });
    
    runBenchmark("GET Operations", 10000, [](int sock, int i) {
        std::string cmd = "GET key" + std::to_string(i);
        sendCommand(sock, cmd);
    });
    
    runBenchmark("DEL Operations", 10000, [](int sock, int i) {
        std::string cmd = "DEL key" + std::to_string(i);
        sendCommand(sock, cmd);
    });

    runParallelBenchmark();
    
    std::cout << "Benchmark Complete!\n";
    
    return 0;
}