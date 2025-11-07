#include "server/Server.h"
#include <iostream>
#include <csignal>
#include <atomic>
#include <vector>

std::atomic<bool> running{true};
std::unique_ptr<Server> server;

void signalHandler(int signal) {
    std::cout << "\nReceived signal " << signal << ", shutting down..." << std::endl;
    if (running.exchange(false)) {
        if (server) {
            server->stop();
        }
    }
}

int main(int argc, char* argv[]) {
    // Set up signal handlers
    struct sigaction sigIntHandler;
    sigIntHandler.sa_handler = signalHandler;
    sigemptyset(&sigIntHandler.sa_mask);
    sigIntHandler.sa_flags = 0;
    sigaction(SIGINT, &sigIntHandler, NULL);
    sigaction(SIGTERM, &sigIntHandler, NULL);
    
    std::vector<int> ports = {
        4200
    };
    
    try {
        server = std::make_unique<Server>(ports, 12);
        
        if (!server->start()) {
            std::cerr << "Failed to start universal server" << std::endl;
            return 1;
        }
        
        std::cout << "Universal server running on ports: ";
        for (int port : ports) {
            std::cout << port << " ";
        }
        std::cout << ". Press Ctrl+C to stop." << std::endl;
        
        while (running && server->isRunning()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    std::cout << "Universal server shutdown complete" << std::endl;
    return 0;
}