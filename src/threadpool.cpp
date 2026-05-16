#include "threadpool.h"
#include <iostream>

ThreadPool::ThreadPool(int numThreads) : stop(false) {
    // 6 threads
    for (int i = 0; i < numThreads; i++) {
        workers.emplace_back(&ThreadPool::workerLoop, this);
    }
    std::cout << numThreads << " threads ready\n";
}

ThreadPool::~ThreadPool() {

    stop = true;
    cv.notify_all();
    
    for (auto& worker : workers) {
        if (worker.joinable())
            worker.join();
    }
}

void ThreadPool::enqueue(std::function<void()> task) {
    {
        std::lock_guard<std::mutex> lock(queueMutex);
        taskQueue.push(task);
    }
    
    cv.notify_one();
}

void ThreadPool::workerLoop() {
    while (true) {
        std::function<void()> task;
        
        {
            std::unique_lock<std::mutex> lock(queueMutex);
            
          
            cv.wait(lock, [this] {
                return !taskQueue.empty() || stop;
            });
            
          
            if (stop && taskQueue.empty()) return;
            
    
            task = taskQueue.front();
            taskQueue.pop();
        }
        
    
        task();
    }
}