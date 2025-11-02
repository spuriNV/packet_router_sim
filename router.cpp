#include "router.hpp"
#include <random>
#include <thread>
#include <chrono>
#include <algorithm>

Router::Router(size_t num_output_queues) 
    : num_output_queues_(num_output_queues) {
    // Initialize output queues
    for (size_t i = 0; i < num_output_queues; ++i) {
        std::string port_name = "eth" + std::to_string(i);
        output_queues_[port_name] = std::queue<Packet>();
        // Use try_emplace to default-construct mutex and condition_variable
        output_mutexes_.try_emplace(port_name);
        output_cvs_.try_emplace(port_name);
    }
    
    // Initialize stats
    for (size_t i = 0; i < 10; ++i) {
        stats_.packets_per_output[i] = 0;
    }
}

Router::~Router() {
    stop();
}

void Router::start() {
    if (running_.exchange(true)) {
        return; // Already running
    }
    router_thread_ = std::thread(&Router::routerCoreThread, this);
}

void Router::stop() {
    if (!running_.exchange(false)) {
        return; // Already stopped
    }
    
    input_cv_.notify_all();
    if (router_thread_.joinable()) {
        router_thread_.join();
    }
}

bool Router::enqueuePacket(const Packet& packet) {
    std::lock_guard<std::mutex> lock(input_mutex_);
    
    // Simple queue size limit to prevent memory issues
    if (input_queue_.size() > 10000) {
        stats_.packets_dropped++;
        return false;
    }
    
    input_queue_.push(packet);
    input_cv_.notify_one();
    return true;
}

void Router::addRoute(const std::string& destination, const std::string& output_port) {
    std::lock_guard<std::mutex> lock(routing_mutex_);
    routing_table_[destination] = output_port;
}

void Router::removeRoute(const std::string& destination) {
    std::lock_guard<std::mutex> lock(routing_mutex_);
    routing_table_.erase(destination);
}

std::string Router::lookupDestination(const std::string& dest_ip) {
    std::lock_guard<std::mutex> lock(routing_mutex_);
    
    // Exact match first
    auto it = routing_table_.find(dest_ip);
    if (it != routing_table_.end()) {
        return it->second;
    }
    
    // Try longest prefix match (simplified)
    std::string best_match;
    size_t best_match_len = 0;
    
    for (const auto& [dest, port] : routing_table_) {
        // Check if dest_ip starts with dest (or vice versa for CIDR-like matching)
        if (dest_ip.find(dest) == 0 || dest.find(dest_ip) == 0) {
            size_t match_len = std::min(dest.length(), dest_ip.length());
            if (match_len > best_match_len) {
                best_match_len = match_len;
                best_match = port;
            }
        }
    }
    
    if (!best_match.empty()) {
        return best_match;
    }
    
    // Default: round-robin based on hash
    size_t hash = std::hash<std::string>{}(dest_ip);
    return "eth" + std::to_string(hash % num_output_queues_);
}

size_t Router::getOutputQueueSize(const std::string& output_port) {
    auto it = output_queues_.find(output_port);
    if (it != output_queues_.end()) {
        std::lock_guard<std::mutex> lock(output_mutexes_[output_port]);
        return it->second.size();
    }
    return 0;
}

void Router::routerCoreThread() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<double> dis(0.0, 1.0);
    
    while (running_) {
        Packet packet;
        bool packet_available = false;
        
        // Wait for packet with timeout
        {
            std::unique_lock<std::mutex> lock(input_mutex_);
            if (input_cv_.wait_for(lock, std::chrono::milliseconds(100), 
                                  [this] { return !input_queue_.empty(); })) {
                if (!input_queue_.empty()) {
                    packet = input_queue_.front();
                    input_queue_.pop();
                    packet_available = true;
                }
            }
        }
        
        if (!packet_available) {
            continue;
        }
        
        // Simulate latency if configured
        if (latency_ms_ > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(latency_ms_));
        }
        
        // Check drop probability
        if (drop_probability_ > 0.0 && dis(gen) < drop_probability_) {
            stats_.packets_dropped++;
            continue;
        }
        
        // Lookup destination
        std::string output_port = lookupDestination(packet.destination_ip);
        
        // Forward to output queue
        auto it = output_queues_.find(output_port);
        if (it != output_queues_.end()) {
            std::lock_guard<std::mutex> lock(output_mutexes_[output_port]);
            
            if (it->second.size() < 10000) {
                packet.processed_at = std::chrono::steady_clock::now();
                it->second.push(packet);
                output_cvs_[output_port].notify_one();
                
                // Update statistics
                stats_.packets_processed++;
                stats_.total_bytes_processed += packet.size;
                
                // Update per-output stats (simplified indexing)
                size_t port_idx = 0;
                try {
                    port_idx = std::stoi(output_port.substr(3));
                } catch (...) {
                    port_idx = 0;
                }
                if (port_idx < 10) {
                    stats_.packets_per_output[port_idx]++;
                }
            } else {
                stats_.packets_dropped++;
            }
        } else {
            stats_.packets_dropped++;
        }
    }
}
