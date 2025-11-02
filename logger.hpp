#ifndef LOGGER_HPP
#define LOGGER_HPP

#include "router.hpp"
#include "port.hpp"
#include <vector>
#include <thread>
#include <atomic>
#include <chrono>

class Logger {
public:
    Logger(Router& router, const std::vector<Port*>& ports);
    ~Logger();
    
    void start();
    void stop();
    
private:
    void logThread();
    void printStats();
    
    Router& router_;
    const std::vector<Port*>& ports_;
    std::thread log_thread_;
    std::atomic<bool> running_{false};
    
    uint64_t last_packets_processed_{0};
    uint64_t last_packets_dropped_{0};
    std::chrono::steady_clock::time_point last_log_time_;
};

#endif // LOGGER_HPP
