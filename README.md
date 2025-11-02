# 🧵 Multi-Threaded Packet Router Simulator

A C++17 implementation of a simplified network switch/router simulator that demonstrates multi-threaded packet processing, routing tables, and statistics tracking.

## 🏗️ Architecture

```
Main Thread
 │
 ├── Port Threads (N input ports)
 │     ├── Generate packets at configurable rate
 │     ├── Push to shared input queue
 │     └── Track sent/dropped statistics
 │
 ├── Router Core Thread
 │     ├── Pull packets from input queue
 │     ├── Lookup destination in routing table
 │     ├── Apply latency simulation (optional)
 │     ├── Apply packet drop probability (optional)
 │     └── Forward to output queue
 │
 └── Logger Thread
       ├── Collect statistics every 1 second
       ├── Calculate throughput (packets/sec)
       └── Display per-port and aggregate stats
```

### Component Overview

- **Packet**: Represents a network packet with source/destination IPs, payload, and metadata
- **Router**: Core routing engine with input/output queues, routing table, and statistics
- **Port**: Input port threads that generate and inject packets into the router
- **Logger**: Background thread that periodically prints statistics

## 🔧 Building

### Prerequisites
- C++17 compatible compiler (g++, clang++)
- CMake 3.10+

### Build Instructions

```bash
mkdir build
cd build
cmake ..
make
```

## 🚀 Usage

### Basic Run

```bash
./router_sim [num_input_ports] [packets_per_second]
```

Example:
```bash
./router_sim 4 50
```

This starts the simulator with 4 input ports, each generating 50 packets per second.

### Interactive Commands

Once running, you can use these commands:

- `addroute <destination_ip> <output_port>` - Add a routing rule
  ```
  addroute 192.168.2.1 eth0
  ```

- `delroute <destination_ip>` - Remove a routing rule
  ```
  delroute 192.168.2.1
  ```

- `setdrop <probability>` - Set packet drop probability (0.0-1.0)
  ```
  setdrop 0.1
  ```

- `setlatency <ms>` - Set processing latency in milliseconds
  ```
  setlatency 5
  ```

- `stats` - Print current statistics immediately

- `help` - Show command help

- `quit` - Exit the simulator

### Example Session

```
🧵 Multi-Threaded Packet Router Simulator
==========================================
Configuration:
  Input Ports: 4
  Output Queues: 4
  Packets/Second per Port: 50

Starting router...
Router started! Type 'help' for commands.
> addroute 192.168.5.0 eth1
✓ Added route: 192.168.5.0 -> eth1
> setdrop 0.05
✓ Set drop probability to: 0.05
> stats
Current Statistics:
  Processed: 1250
  Dropped: 65
  Total Bytes: 1850000
> quit
Shutting down...
Router stopped.
```

## 📊 Statistics Output

The logger thread outputs statistics every second:

```
========== Router Statistics ==========
Time: 10.50s
Throughput: 198.45 packets/sec
Total Processed: 2083
Total Dropped: 17
Total Bytes: 3120000
Drop Rate: 0.81%

--- Per-Output Queue Stats ---
eth0: 520 packets, queue size: 12
eth1: 521 packets, queue size: 8
eth2: 522 packets, queue size: 15
eth3: 520 packets, queue size: 10

--- Input Port Stats ---
Port 0: 520 sent, 0 dropped
Port 1: 521 sent, 0 dropped
Port 2: 522 sent, 0 dropped
Port 3: 523 sent, 0 dropped
========================================
```

## 🧠 Key Concepts Demonstrated

### Threading & Synchronization
- `std::thread` for concurrent execution
- `std::mutex` for protecting shared data structures
- `std::condition_variable` for efficient thread synchronization
- `std::atomic` for lock-free statistics counters

### Data Structures
- `std::queue` for packet buffers
- `std::unordered_map` for routing table (O(1) lookup)
- Thread-safe access patterns

### Design Patterns
- Producer-consumer pattern (ports → router)
- Separate concerns (routing, logging, packet generation)
- Clean modular design with separate classes

## 📁 File Structure

```
packet_router_sim/
├── main.cpp           # Main entry point and CLI
├── router.hpp/cpp     # Router core with routing table
├── port.hpp/cpp       # Input port packet generators
├── logger.hpp/cpp     # Statistics logger
├── packet.hpp         # Packet data structure
├── CMakeLists.txt     # Build configuration
└── README.md          # This file
```

## 🎯 Features

✅ Multi-threaded packet generation and routing  
✅ Configurable routing table with longest prefix matching  
✅ Packet drop probability simulation  
✅ Processing latency simulation  
✅ Real-time statistics tracking  
✅ Interactive CLI for runtime configuration  
✅ Thread-safe queue management  
✅ Per-port and aggregate statistics  

## 🔮 Possible Extensions

- JSON configuration file support (using nlohmann/json)
- Unit tests with GoogleTest
- More sophisticated routing algorithms (OSPF, BGP-like)
- Packet prioritization and QoS
- Network topology visualization
- Export statistics to file
- Support for different packet types

## 📝 License

This is a demonstration project for educational purposes.

---

**Note**: This simulator is inspired by how network switches/routers handle packet flows internally, similar to Nokia's photonic switch architecture.
