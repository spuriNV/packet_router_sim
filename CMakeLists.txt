cmake_minimum_required(VERSION 3.10)
project(PacketRouterSimulator)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Compiler flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pthread")

# Source files
set(SOURCES
    main.cpp
    router.cpp
    port.cpp
    logger.cpp
)

set(HEADERS
    packet.hpp
    router.hpp
    port.hpp
    logger.hpp
)

# Create executable
add_executable(router_sim ${SOURCES} ${HEADERS})

# Threading
target_link_libraries(router_sim pthread)
