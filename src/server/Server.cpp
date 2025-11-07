#include "server/Server.h"
#include "server/ClientHandler.h"
#include "common/OsmoPorts.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include <poll.h>


Server::Server(const std::vector<int>& ports, size_t threadCount)
    : listenPorts(ports), threadPool(threadCount), controlInterface(*this) {
    
    std::string portsStr;
    for (int port : ports) {
        if (!portsStr.empty()) portsStr += ", ";
        portsStr += std::to_string(port);
    }
}


bool Server::start() {
    if (!initializeSockets()) {
        return false;
    }
    
    running = true;
    

    if (!controlInterface.start()) {
        logger.logEvent("WARNING: Failed to start control interface");
    }
    
    for (size_t i = 0; i < serverSockets.size(); ++i) {
        acceptorThreads.emplace_back(&Server::acceptorLoop, this, i);
    }
    
    std::string portsStr;
    for (int port : listenPorts) {
        if (!portsStr.empty()) portsStr += ", ";
        portsStr += std::to_string(port);
    }
    
    logger.logEvent("Universal server started successfully on ports: " + portsStr);
    return true;
}


void Server::stop() {
    if (!running.exchange(false)) return;
    
    controlInterface.stop();
    
    for (int socket : serverSockets) {
        if (socket >= 0) {
            shutdown(socket, SHUT_RDWR);
            close(socket);
        }
    }
    serverSockets.clear();
    
    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        for (auto& client : clients) {
            shutdown(client.first, SHUT_RDWR);
            close(client.first);
        }
        clients.clear();
    }
    
    for (auto& thread : acceptorThreads) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    acceptorThreads.clear();
    
    logger.logEvent("Universal server stopped");
}

Server::~Server() {
    stop();
}


void Server::acceptorLoop(int portIndex) {
    int serverSocket = serverSockets[portIndex];
    int port = listenPorts[portIndex];
    
    while (running) {
        struct pollfd pfd;
        pfd.fd = serverSocket;
        pfd.events = POLLIN;
        
        int ready = poll(&pfd, 1, 100);
        
        if (ready < 0) {
            break;
        }
        
        if (ready == 0) {
            continue;
        }
        
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        
        int clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientLen);
        if (clientSocket < 0) {
            continue;
        }
        
        char clientIP[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &clientAddr.sin_addr, clientIP, INET_ADDRSTRLEN);
        int clientPort = ntohs(clientAddr.sin_port);
        std::string clientInfo = std::string(clientIP) + ":" + std::to_string(clientPort) +
                               " (port " + std::to_string(port) + ")";
        
        logger.logConnection(clientInfo, true);
        
        threadPool.enqueue([this, clientSocket, clientPort]() {
            handleClient(clientSocket, clientPort);
        });
    }
}


void Server::handleClient(int clientSocket, int clientPort) {
    auto handler = std::make_shared<ClientHandler>(clientSocket, *this, clientPort);
    
    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        clients[clientSocket] = handler;
    }
    
    handler->run();
    
    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        clients.erase(clientSocket);
    }
    
    close(clientSocket);
}

void Server::registerComponent(ComponentType compType, int clientPort) {
    controlInterface.registerComponent(compType, clientPort);
}

void Server::unregisterComponent(ComponentType compType) {
    controlInterface.unregisterComponent(compType);
}

void Server::broadcastMessage(const Message& msg) {
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (auto& client : clients) {
        client.second->sendMessage(msg);
    }
}

bool Server::initializeSockets() {
    for (int port : listenPorts) {
        int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
        if (serverSocket < 0) {
            logger.logEvent("ERROR: Failed to create socket for port " + std::to_string(port));
            return false;
        }
        
        int opt = 1;
        if (setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
            logger.logEvent("ERROR: Failed to set socket options for port " + std::to_string(port));
            close(serverSocket);
            return false;
        }
        
        sockaddr_in serverAddr{};
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_addr.s_addr = INADDR_ANY;
        serverAddr.sin_port = htons(port);
        
        if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
            logger.logEvent("ERROR: Failed to bind socket for port " + std::to_string(port));
            close(serverSocket);
            return false;
        }
        
        if (listen(serverSocket, SOMAXCONN) < 0) {
            logger.logEvent("ERROR: Failed to listen on socket for port " + std::to_string(port));
            close(serverSocket);
            return false;
        }
        
        serverSockets.push_back(serverSocket);
        logger.logEvent("Socket initialized for port " + std::to_string(port));
    }
    
    return true;
}