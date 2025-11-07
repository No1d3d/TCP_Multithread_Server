cmake_minimum_required(VERSION 3.10)
project(cpp-proxy-api)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include directories
include_directories(include)

# Server sources
set(SERVER_SOURCES
    src/server/main.cpp
    src/server/Server.cpp
    src/server/ClientHandler.cpp
    src/server/ThreadPool.cpp
    src/server/ControlInterface.cpp
    src/common/Logger.cpp
    src/common/Message.cpp
    src/common/NetworkUtils.cpp
)

# Client sources
set(CLIENT_SOURCES
    src/client/client.c
    src/client/client_message.c
)

# Executables
add_executable(proxy-server ${SERVER_SOURCES})
add_executable(proxy-client ${CLIENT_SOURCES})

# Dependencies
find_package(Threads REQUIRED)
target_link_libraries(proxy-server Threads::Threads)
target_link_libraries(proxy-client Threads::Threads)

install(TARGETS proxy-server DESTINATION bin)
install(TARGETS proxy-client DESTINATION bin)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -O2)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -O2)
endif()