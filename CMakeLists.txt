cmake_minimum_required(VERSION 3.10)
project(TCP_Communication C)

set(CMAKE_C_STANDARD 11)

# Platform-specific settings
if(WIN32)
    add_definitions(-DWIN32_LEAN_AND_MEAN)
    set(PLATFORM_LIBS ws2_32)
else()
    set(PLATFORM_LIBS)
endif()

# Server executable
add_executable(tcp_server src/tcp_server.c)
target_link_libraries(tcp_server ${PLATFORM_LIBS})

# Client executable  
add_executable(tcp_client src/tcp_client.c)
target_link_libraries(tcp_client ${PLATFORM_LIBS})

# Include directories
target_include_directories(tcp_server PRIVATE include)
target_include_directories(tcp_client PRIVATE include)