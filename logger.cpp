#include "logger.hpp"
#include <iostream>
#include <iomanip>
#include <chrono>

Logger::Logger(Router& router, const std::vector<Port*>& ports)
    : router_(router), ports_(ports),
      last_log_time_(std::chrono::steady_clock::now()) {
}

Logger::~Logger() {
    stop();
}

void Logger::start() {
    if (running_.exchange(true)) {
        return;
    }
    log_thread_ = std::thread(&Logger::logThread, this);
}

void Logger::stop() {
    if (!running_.exchange(false)) {
        return;
    }
    if (log_thread_.joinable()) {
        log_thread_.join();
    }
}

void Logger::printStats() {
    auto& stats = router_.getStats();
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        now - last_log_time_).count();
    
    if (elapsed == 0) elapsed = 1; // Avoid division by zero
    
    uint64_t current_processed = stats.packets_processed.load();
    uint64_t current_dropped = stats.packets_dropped.load();
    
    uint64_t delta_processed = current_processed - last_packets_processed_;
    uint64_t delta_dropped = current_dropped - last_packets_dropped_;
    
    double pps = (delta_processed * 1000.0) / elapsed;
    
    std::cout << "\n========== Router Statistics ==========" << std::endl;
    std::cout << "Time: " << std::fixed << std::setprecision(2) 
              << (elapsed / 1000.0) << "s" << std::endl;
    std::cout << "Throughput: " << pps << " packets/sec" << std::endl;
    std::cout << "Total Processed: " << current_processed << std::endl;
    std::cout << "Total Dropped: " << current_dropped << std::endl;
    std::cout << "Total Bytes: " << stats.total_bytes_processed.load() << std::endl;
    
    if (current_processed + current_dropped > 0) {
        double drop_rate = (100.0 * current_dropped) / 
                          (current_processed + current_dropped);
        std::cout << "Drop Rate: " << std::setprecision(2) << drop_rate << "%" << std::endl;
    }
    
    std::cout << "\n--- Per-Output Queue Stats ---" << std::endl;
    for (size_t i = 0; i < 4; ++i) {
        std::string port = "eth" + std::to_string(i);
        size_t queue_size = router_.getOutputQueueSize(port);
        uint64_t port_packets = stats.packets_per_output[i].load();
        std::cout << port << ": " << port_packets << " packets, "
                  << "queue size: " << queue_size << std::endl;
    }
    
    std::cout << "\n--- Input Port Stats ---" << std::endl;
    for (const auto* port : ports_) {
        if (port) {
            const auto& port_stats = port->getStats();
            std::cout << "Port " << port->getPortId() << ": "
                      << port_stats.packets_sent.load() << " sent, "
                      << port_stats.packets_dropped.load() << " dropped" << std::endl;
        }
    }
    
    std::cout << "========================================" << std::endl;
    
    last_packets_processed_ = current_processed;
    last_packets_dropped_ = current_dropped;
    last_log_time_ = now;
}

void Logger::logThread() {
    while (running_) {
        printStats();
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}
