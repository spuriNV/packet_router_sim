#include "router.hpp"
#include "port.hpp"
#include "logger.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <sstream>
#include <algorithm>

void printHelp() {
    std::cout << "\n=== Packet Router Simulator Commands ===" << std::endl;
    std::cout << "addroute <destination_ip> <output_port>  - Add routing rule" << std::endl;
    std::cout << "delroute <destination_ip>                - Remove routing rule" << std::endl;
    std::cout << "setdrop <probability>                    - Set packet drop probability (0.0-1.0)" << std::endl;
    std::cout << "setlatency <ms>                          - Set processing latency in milliseconds" << std::endl;
    std::cout << "stats                                    - Print current statistics" << std::endl;
    std::cout << "help                                     - Show this help message" << std::endl;
    std::cout << "quit                                     - Exit the simulator" << std::endl;
    std::cout << "==========================================\n" << std::endl;
}

void handleCommand(const std::string& line, Router& router) {
    std::istringstream iss(line);
    std::string cmd;
    iss >> cmd;
    
    if (cmd == "addroute") {
        std::string dest_ip, output_port;
        iss >> dest_ip >> output_port;
        if (!dest_ip.empty() && !output_port.empty()) {
            router.addRoute(dest_ip, output_port);
            std::cout << "✓ Added route: " << dest_ip << " -> " << output_port << std::endl;
        } else {
            std::cout << "✗ Usage: addroute <destination_ip> <output_port>" << std::endl;
        }
    }
    else if (cmd == "delroute") {
        std::string dest_ip;
        iss >> dest_ip;
        if (!dest_ip.empty()) {
            router.removeRoute(dest_ip);
            std::cout << "✓ Removed route for: " << dest_ip << std::endl;
        } else {
            std::cout << "✗ Usage: delroute <destination_ip>" << std::endl;
        }
    }
    else if (cmd == "setdrop") {
        double prob;
        if (iss >> prob && prob >= 0.0 && prob <= 1.0) {
            router.setDropProbability(prob);
            std::cout << "✓ Set drop probability to: " << prob << std::endl;
        } else {
            std::cout << "✗ Usage: setdrop <probability> (0.0-1.0)" << std::endl;
        }
    }
    else if (cmd == "setlatency") {
        size_t ms;
        if (iss >> ms) {
            router.setLatencyMs(ms);
            std::cout << "✓ Set latency to: " << ms << " ms" << std::endl;
        } else {
            std::cout << "✗ Usage: setlatency <milliseconds>" << std::endl;
        }
    }
    else if (cmd == "stats") {
        auto& stats = router.getStats();
        std::cout << "\nCurrent Statistics:" << std::endl;
        std::cout << "  Processed: " << stats.packets_processed.load() << std::endl;
        std::cout << "  Dropped: " << stats.packets_dropped.load() << std::endl;
        std::cout << "  Total Bytes: " << stats.total_bytes_processed.load() << std::endl;
    }
    else if (cmd == "help") {
        printHelp();
    }
    else if (cmd == "quit" || cmd == "exit") {
        // Will be handled by main loop
    }
    else if (!cmd.empty()) {
        std::cout << "✗ Unknown command: " << cmd << ". Type 'help' for commands." << std::endl;
    }
}

int main(int argc, char* argv[]) {
    std::cout << "🧵 Multi-Threaded Packet Router Simulator" << std::endl;
    std::cout << "==========================================" << std::endl;
    
    // Configuration
    size_t num_input_ports = 4;
    size_t num_output_queues = 4;
    size_t packets_per_second = 50;
    
    if (argc > 1) {
        num_input_ports = std::stoul(argv[1]);
    }
    if (argc > 2) {
        packets_per_second = std::stoul(argv[2]);
    }
    
    std::cout << "Configuration:" << std::endl;
    std::cout << "  Input Ports: " << num_input_ports << std::endl;
    std::cout << "  Output Queues: " << num_output_queues << std::endl;
    std::cout << "  Packets/Second per Port: " << packets_per_second << std::endl;
    std::cout << "\nStarting router..." << std::endl;
    
    // Create router
    Router router(num_output_queues);
    router.start();
    
    // Create input ports
    std::vector<std::unique_ptr<Port>> ports;
    for (size_t i = 0; i < num_input_ports; ++i) {
        std::string base_ip = "192.168." + std::to_string(i + 1) + ".";
        auto port = std::make_unique<Port>(i, router, base_ip, packets_per_second);
        port->start();
        ports.push_back(std::move(port));
    }
    
    // Create logger
    std::vector<Port*> port_ptrs;
    for (const auto& port : ports) {
        port_ptrs.push_back(port.get());
    }
    Logger logger(router, port_ptrs);
    logger.start();
    
    // Add some default routes
    router.addRoute("192.168.2.0", "eth0");
    router.addRoute("192.168.3.0", "eth1");
    router.addRoute("192.168.4.0", "eth2");
    
    std::cout << "Router started! Type 'help' for commands." << std::endl;
    
    // CLI loop
    std::string line;
    while (std::getline(std::cin, line)) {
        std::string cmd = line;
        std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::tolower);
        cmd.erase(0, cmd.find_first_not_of(" \t"));
        
        if (cmd == "quit" || cmd == "exit") {
            break;
        }
        
        handleCommand(line, router);
    }
    
    // Cleanup
    std::cout << "\nShutting down..." << std::endl;
    logger.stop();
    for (auto& port : ports) {
        port->stop();
    }
    router.stop();
    std::cout << "Router stopped." << std::endl;
    
    return 0;
}
