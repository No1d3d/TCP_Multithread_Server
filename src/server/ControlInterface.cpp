#include "ControlInterface.h"
#include "Server.h"
#include "Logger.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include <sstream>
#include <algorithm>

ControlInterface::ControlInterface(Server& srv) 
    : server(srv), logger(srv.getLogger()), controlSocket(-1) {
}

ControlInterface::~ControlInterface() {
    stop();
}

bool ControlInterface::initializeSocket() {
    controlSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (controlSocket < 0) {
        return false;
    }
    
    int opt = 1;
    if (setsockopt(controlSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        close(controlSocket);
        return false;
    }
    
    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(CONTROL_PORT);
    
    if (bind(controlSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        close(controlSocket);
        return false;
    }
    
    if (listen(controlSocket, SOMAXCONN) < 0) {
        close(controlSocket);
        return false;
    }
    
    return true;
}

bool ControlInterface::start() {
    if (!initializeSocket()) {
        return false;
    }
    
    running = true;
    acceptorThread = std::thread(&ControlInterface::acceptorLoop, this);
    
    logger.logEvent("Control interface started on port " + std::to_string(CONTROL_PORT));
    return true;
}

void ControlInterface::stop() {
    if (!running.exchange(false)) return;
    
    if (controlSocket >= 0) {
        shutdown(controlSocket, SHUT_RDWR);
        close(controlSocket);
        controlSocket = -1;
    }
    
    if (acceptorThread.joinable()) {
        acceptorThread.join();
    }
    
    logger.logEvent("Control interface stopped");
}

void ControlInterface::acceptorLoop() {
    while (running) {
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        
        int clientSocket = accept(controlSocket, (sockaddr*)&clientAddr, &clientLen);
        if (clientSocket < 0) {
            if (running) continue;
            break;
        }
        
        char clientIP[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &clientAddr.sin_addr, clientIP, INET_ADDRSTRLEN);
        std::string clientInfo = std::string(clientIP) + ":" + std::to_string(ntohs(clientAddr.sin_port));
        
        logger.logConnection("Control client " + clientInfo, true);
        
        std::thread([this, clientSocket]() {
            handleControlClient(clientSocket);
        }).detach();
    }
}

void ControlInterface::handleControlClient(int clientSocket) {
    sendToClient(clientSocket, "Welcome to Server Control Interface\r\n");
    sendToClient(clientSocket, "Type 'help' for available commands\r\n");
    
    char buffer[1024];
    while (running) {
        sendToClient(clientSocket, "server> ");
        
        ssize_t bytesRead = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytesRead <= 0) {
            break;
        }
        
        buffer[bytesRead] = '\0';
        
        std::string command(buffer);
        command.erase(std::remove(command.begin(), command.end(), '\r'), command.end());
        command.erase(std::remove(command.begin(), command.end(), '\n'), command.end());
        
        if (command == "quit" || command == "exit") {
            break;
        }
        
        processCommand(clientSocket, command);
    }
    
    close(clientSocket);
}

void ControlInterface::processCommand(int clientSocket, const std::string& command) {
    if (command == "help") {
        sendToClient(clientSocket, "Available commands:\r\n");
        sendToClient(clientSocket, "  show components - List all connected components and their ports\r\n");
        sendToClient(clientSocket, "  show ports      - List all server listening ports\r\n");
        sendToClient(clientSocket, "  status          - Show server status\r\n");
        sendToClient(clientSocket, "  data <DATA>     - Send some data\r\n");
        sendToClient(clientSocket, "  quit, exit      - Disconnect from control interface\r\n");
    }
    else if (command == "show components") {
        auto components = getComponents();
        if (components.empty()) {
            sendToClient(clientSocket, "No components connected\r\n");
        } else {
            sendToClient(clientSocket, "Connected components:\r\n");
            for (const auto& [comp, port] : components) {
                Message dummyMsg;
                std::string compName = dummyMsg.getComponentString(comp);
                sendToClient(clientSocket, "  " + compName + " - " + std::to_string(port) + "\r\n");
            }
        }
    }
    else if (command == "show ports") {
        auto ports = server.getListenPorts();
        sendToClient(clientSocket, "Server listening ports:\r\n");
        for (int port : ports) {
            sendToClient(clientSocket, "  " + std::to_string(port) + "\r\n");
        }
    }
    else if (command == "status") {
        sendToClient(clientSocket, "Server status: " + 
                    std::string(server.isRunning() ? "RUNNING" : "STOPPED") + "\r\n");
        sendToClient(clientSocket, "Connected components: " + 
                    std::to_string(getComponents().size()) + "\r\n");
    }
    else if (command.find("data ") == 0) {
        std::string data_to_send = command.substr(5);
        handleData(clientSocket, ComponentType::CLIENT_TYPE_1, data_to_send);
    }
    else {
        sendToClient(clientSocket, "Unknown command. Type 'help' for available commands.\r\n");
    }
}

void ControlInterface::handleData(int clientSocket, ComponentType component, const std::string& data_to_send) {
    auto components = getComponents();
    if (components.find(component) == components.end()) {
        sendToClient(clientSocket, "ERROR: This component is not connected.\r\n");
        return;
    }
    
    std::string dataContent = "DATA " + data_to_send;
    
    Message dataMsg(MessageType::REQUEST, 
                     ComponentType::SERVER, 
                     component, 
                     dataContent);
    
    server.broadcastMessage(dataMsg);
    
    logger.logEvent("Data request sent: " + data_to_send);
    
    sendToClient(clientSocket, "Data request sent: " + data_to_send + "\r\n");
}

void ControlInterface::sendToClient(int clientSocket, const std::string& message) {
    send(clientSocket, message.c_str(), message.length(), 0);
}

void ControlInterface::registerComponent(ComponentType compType, int clientPort) {
    std::lock_guard<std::mutex> lock(portsMutex);
    componentPorts[compType] = clientPort;
    
    Message dummyMsg;
    std::string compName = dummyMsg.getComponentString(compType);
    logger.logEvent("Registered component: " + compName + " on port " + std::to_string(clientPort));
}

void ControlInterface::unregisterComponent(ComponentType compType) {
    std::lock_guard<std::mutex> lock(portsMutex);
    componentPorts.erase(compType);
    
    Message dummyMsg;
    std::string compName = dummyMsg.getComponentString(compType);
    logger.logEvent("Unregistered component: " + compName);
}

std::map<ComponentType, int> ControlInterface::getComponents() const {
    std::lock_guard<std::mutex> lock(portsMutex);
    return componentPorts;
}