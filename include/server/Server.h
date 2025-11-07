#ifndef SERVER_H
#define SERVER_H

#include <map>
#include <memory>
#include <thread>
#include <atomic>
#include <vector>
#include "Logger.h"
#include "Message.h"
#include "ThreadPool.h"
#include "ControlInterface.h"

class ClientHandler;

class Server {
private:
    std::vector<int> serverSockets;
    std::atomic<bool> running{false};
    std::vector<std::thread> acceptorThreads;
    
    Logger logger;
    ThreadPool threadPool;
    ControlInterface controlInterface;
    
    std::map<int, std::shared_ptr<ClientHandler>> clients;
    std::mutex clientsMutex;
    
    std::vector<int> listenPorts;
    
    bool initializeSockets();
    void acceptorLoop(int portIndex);
    void handleClient(int clientSocket, int clientPort);
    
public:
    Server(const std::vector<int>& ports, size_t threadCount = 8);
    ~Server();
    
    bool start();
    void stop();
    void broadcastMessage(const Message& msg);
    void registerComponent(ComponentType compType, int clientPort);
    void unregisterComponent(ComponentType compType);
    
    const std::vector<int>& getListenPorts() const { return listenPorts; }
    Logger& getLogger() { return logger; }
    bool isRunning() const { return running; }
    ControlInterface& getControlInterface() { return controlInterface; }
};

#endif