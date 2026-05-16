#include "server.h"
#include "Kvstore.h"
#include <iostream>

int main() {
    KVStore store;
    Server server(8080, store);
    
    std::cout << "Starting KVStore...\n";
    server.start();
    
    return 0;
}