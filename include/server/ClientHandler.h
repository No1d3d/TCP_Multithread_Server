#ifndef CLIENTHANDLER_H
#define CLIENTHANDLER_H

#include <memory>
#include <atomic>

class Server;
class Logger;
enum class ComponentType;
struct Message;

class ClientHandler : public std::enable_shared_from_this<ClientHandler> {
private:
    int clientSocket;
    Server& server;
    Logger& logger;
    int clientPort;
    
    std::atomic<bool> connected{false};
    ComponentType clientType;
    bool componentIdentified{false};
    
    bool receiveMessage(Message& msg);
    bool sendRaw(const std::string& data);
    
    void handleRequest(const Message& msg);
    void handleResponse(const Message& msg);
    void handleCommand(const Message& msg);
    void handleNotification(const Message& msg);
    void identifyComponent(const Message& msg);
    
public:
    ClientHandler(int socket, Server& srv, int port);
    ~ClientHandler();
    
    void run();
    void stop();
    bool sendMessage(const Message& msg);
    
    ComponentType getClientType() const { return clientType; }
    bool isConnected() const { return connected; }
    int getClientPort() const { return clientPort; }
};

#endif