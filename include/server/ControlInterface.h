#ifndef CONTROLINTERFACE_H
#define CONTROLINTERFACE_H

#include <map>
#include <memory>
#include <thread>
#include <atomic>
#include <string>
#include <mutex>
#include "Message.h"

class Server;
class Logger;

class ControlInterface {
private:
    int controlSocket;
    Server& server;
    Logger& logger;
    std::atomic<bool> running{false};
    std::thread acceptorThread;
    
    std::map<ComponentType, int> componentPorts;
    mutable std::mutex portsMutex;
    
    const int CONTROL_PORT = 4242;
    
    bool initializeSocket();
    void acceptorLoop();
    void handleControlClient(int clientSocket);
    void processCommand(int clientSocket, const std::string& command);
    void sendToClient(int clientSocket, const std::string& message);
    void handleData(int clientSocket, ComponentType component, const std::string& data_to_send);
    
public:
    ControlInterface(Server& srv);
    ~ControlInterface();
    
    bool start();
    void stop();
    void registerComponent(ComponentType compType, int clientPort);
    void unregisterComponent(ComponentType compType);
    std::map<ComponentType, int> getComponents() const;
};

#endif