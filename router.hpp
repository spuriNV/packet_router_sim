#ifndef ROUTER_HPP
#define ROUTER_HPP

#include "packet.hpp"
#include <string>
#include <unordered_map>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <vector>

class Router {
public:
    Router(size_t num_output_queues = 4);
    ~Router();
    
    // Start the router core thread
    void start();
    void stop();
    
    // Add packet to input queue (called by input ports)
    bool enqueuePacket(const Packet& packet);
    
    // Add routing rule
    void addRoute(const std::string& destination, const std::string& output_port);
    
    // Remove routing rule
    void removeRoute(const std::string& destination);
    
    // Get statistics
    struct Stats {
        std::atomic<uint64_t> packets_processed{0};
        std::atomic<uint64_t> packets_dropped{0};
        std::atomic<uint64_t> total_bytes_processed{0};
        std::atomic<uint64_t> packets_per_output[10];
    };
    
    Stats& getStats() { return stats_; }
    
    // Get output queue size for a port
    size_t getOutputQueueSize(const std::string& output_port);
    
    // Configuration
    void setDropProbability(double prob) { drop_probability_ = prob; }
    void setLatencyMs(size_t ms) { latency_ms_ = ms; }
    
private:
    void routerCoreThread();
    std::string lookupDestination(const std::string& dest_ip);
    
    std::queue<Packet> input_queue_;
    std::mutex input_mutex_;
    std::condition_variable input_cv_;
    
    // Output queues: map from output port name to queue
    std::unordered_map<std::string, std::queue<Packet>> output_queues_;
    std::unordered_map<std::string, std::mutex> output_mutexes_;
    std::unordered_map<std::string, std::condition_variable> output_cvs_;
    
    // Routing table: destination -> output port
    std::unordered_map<std::string, std::string> routing_table_;
    std::mutex routing_mutex_;
    
    std::thread router_thread_;
    std::atomic<bool> running_{false};
    
    Stats stats_;
    double drop_probability_{0.0};
    size_t latency_ms_{0};
    
    size_t num_output_queues_;
};

#endif // ROUTER_HPP
