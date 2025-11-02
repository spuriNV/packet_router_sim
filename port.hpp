#ifndef PORT_HPP
#define PORT_HPP

#include "router.hpp"
#include <string>
#include <thread>
#include <atomic>
#include <random>

class Port {
public:
    Port(size_t port_id, Router& router, 
         const std::string& base_ip = "192.168.1.",
         size_t packets_per_second = 10);
    
    ~Port();
    
    void start();
    void stop();
    
    struct Stats {
        std::atomic<uint64_t> packets_sent{0};
        std::atomic<uint64_t> packets_dropped{0};
    };
    
    const Stats& getStats() const { return stats_; }
    size_t getPortId() const { return port_id_; }
    
private:
    void generatePackets();
    Packet generateRandomPacket();
    
    size_t port_id_;
    Router& router_;
    std::string base_ip_;
    size_t packets_per_second_;
    
    std::thread port_thread_;
    std::atomic<bool> running_{false};
    Stats stats_;
    
    std::random_device rd_;
    std::mt19937 gen_;
};

#endif // PORT_HPP
