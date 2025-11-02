#include "port.hpp"
#include <chrono>
#include <sstream>

Port::Port(size_t port_id, Router& router, 
           const std::string& base_ip, 
           size_t packets_per_second)
    : port_id_(port_id), router_(router), 
      base_ip_(base_ip), packets_per_second_(packets_per_second),
      gen_(rd_()) {
}

Port::~Port() {
    stop();
}

void Port::start() {
    if (running_.exchange(true)) {
        return;
    }
    port_thread_ = std::thread(&Port::generatePackets, this);
}

void Port::stop() {
    if (!running_.exchange(false)) {
        return;
    }
    if (port_thread_.joinable()) {
        port_thread_.join();
    }
}

Packet Port::generateRandomPacket() {
    static std::atomic<uint32_t> global_packet_id{1};
    uint32_t packet_id = global_packet_id++;
    
    // Generate random source IP (same base for this port)
    std::string src_ip = base_ip_ + std::to_string(port_id_);
    
    // Generate random destination IP
    std::uniform_int_distribution<> subnet_dis(1, 255);
    std::uniform_int_distribution<> host_dis(1, 254);
    std::string dst_ip = "192.168." + std::to_string(subnet_dis(gen_)) + "." + 
                         std::to_string(host_dis(gen_));
    
    // Generate random payload
    std::uniform_int_distribution<> size_dis(64, 1500);
    size_t payload_size = size_dis(gen_);
    std::string payload(payload_size, 'X');
    
    return Packet(packet_id, src_ip, dst_ip, payload, payload_size);
}

void Port::generatePackets() {
    auto interval = std::chrono::milliseconds(1000 / packets_per_second_);
    
    while (running_) {
        auto start = std::chrono::steady_clock::now();
        
        Packet packet = generateRandomPacket();
        
        if (router_.enqueuePacket(packet)) {
            stats_.packets_sent++;
        } else {
            stats_.packets_dropped++;
        }
        
        auto end = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            end - start);
        
        if (elapsed < interval) {
            std::this_thread::sleep_for(interval - elapsed);
        }
    }
}
