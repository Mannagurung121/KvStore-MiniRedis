cmake_minimum_required(VERSION 3.16)
project(KVStore)
set(CMAKE_CXX_STANDARD 17)

add_executable(kvserver
    src/main.cpp
    src/Kvstore.cpp
    src/server.cpp
    src/threadpool.cpp
    src/Persistence.cpp
    src/Logger.cpp
    src/AuthManager.cpp
)

add_executable(benchmark
    src/benchmark.cpp
)

add_executable(leader
    src/leader.cpp
    src/Kvstore.cpp
    src/threadpool.cpp
    src/Persistence.cpp
    src/Logger.cpp
)

add_executable(follower
    src/follower.cpp
    src/Kvstore.cpp
    src/threadpool.cpp
    src/Persistence.cpp
    src/Logger.cpp
)

target_link_libraries(kvserver pthread)
target_link_libraries(benchmark pthread)
target_link_libraries(leader pthread)
target_link_libraries(follower pthread)