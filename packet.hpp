#ifndef PACKET_HPP
#define PACKET_HPP

#include <string>
#include <chrono>

struct Packet {
    uint32_t id;
    std::string source_ip;
    std::string destination_ip;
    std::string payload;
    size_t size;
    std::chrono::steady_clock::time_point created_at;
    std::chrono::steady_clock::time_point processed_at;
    
    Packet(uint32_t id, const std::string& src_ip, const std::string& dst_ip, 
           const std::string& payload = "", size_t size = 0)
        : id(id), source_ip(src_ip), destination_ip(dst_ip), 
          payload(payload), size(size > 0 ? size : payload.size()),
          created_at(std::chrono::steady_clock::now()) {}
    
    Packet() : id(0), size(0), created_at(std::chrono::steady_clock::now()) {}
};

#endif // PACKET_HPP
