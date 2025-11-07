#include "ClientHandler.h"
#include "Server.h"
#include "Logger.h"
#include "Message.h"
#include <unistd.h>
#include <cstring>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdexcept>

ClientHandler::ClientHandler(int socket, Server& srv, int port)
    : clientSocket(socket), server(srv), logger(srv.getLogger()), clientPort(port) {
    connected = true;
    clientType = ComponentType::UNKNOWN;
    componentIdentified = false;
}

ClientHandler::~ClientHandler() {
    stop();
}

void ClientHandler::stop() {
    if (connected) {
        connected = false;
        if (clientSocket >= 0) {
            close(clientSocket);
            clientSocket = -1;
        }
        
        if (componentIdentified) {
            server.unregisterComponent(clientType);
        }
    }
}

void ClientHandler::run() {
    while (connected && server.isRunning()) {
        Message msg;
        if (!receiveMessage(msg)) {
            break;
        }
        
        logger.logMessage(msg.sender, msg.receiver, msg.getTypeString(), msg.content);
        
        if (!componentIdentified) {
            identifyComponent(msg);
        }
        
        switch (msg.type) {
            case MessageType::REQUEST:
                handleRequest(msg);
                break;
            case MessageType::RESPONSE:
                handleResponse(msg);
                break;
            case MessageType::COMMAND:
                handleCommand(msg);
                break;
            case MessageType::NOTIFICATION:
                handleNotification(msg);
                break;
            default:
                break;
        }
    }
    
    if (componentIdentified) {
        server.unregisterComponent(clientType);
    }
    
    logger.logConnection("Client disconnected", false);
}

void ClientHandler::identifyComponent(const Message& msg) {
    if (msg.type == MessageType::NOTIFICATION && 
        msg.content.find("CONNECTED") != std::string::npos) {
        
        clientType = msg.sender;
        server.registerComponent(clientType, clientPort);
        componentIdentified = true;
        
        logger.logEvent("Identified component: " + 
                       msg.getComponentString(clientType) + 
                       " on port " + std::to_string(clientPort));
    }
}

bool ClientHandler::receiveMessage(Message& msg) {
    uint32_t networkLength = 0;
    ssize_t bytesRead = recv(clientSocket, &networkLength, sizeof(networkLength), MSG_WAITALL);
    
    if (bytesRead != sizeof(networkLength)) {
        logger.consoleLog("ERROR: Failed to receive message length. Received: " + std::to_string(bytesRead));
        connected = false;
        return false;
    }
    
    uint32_t messageLength = ntohl(networkLength);
    
    if (messageLength == 0 || messageLength > 1024 * 1024) {
        logger.consoleLog("ERROR: Invalid message length: " + std::to_string(messageLength));
        return false;
    }
    
    std::vector<char> buffer(messageLength);
    size_t totalReceived = 0;
    
    while (totalReceived < messageLength) {
        bytesRead = recv(clientSocket, buffer.data() + totalReceived, messageLength - totalReceived, 0);
        if (bytesRead <= 0) {
            logger.consoleLog("ERROR: Failed to receive message data. Received: " + std::to_string(bytesRead));
            connected = false;
            return false;
        }
        totalReceived += bytesRead;
    }
    
    try {
        std::string messageData(buffer.data(), totalReceived);
        msg = Message::deserialize(messageData);
        return true;
    } catch (const std::exception& e) {
        logger.consoleLog("ERROR: Failed to deserialize message: " + std::string(e.what()));
        return false;
    }
}

bool ClientHandler::sendMessage(const Message& msg) {
    std::string serializedData = msg.serialize();
    
    uint32_t messageLength = htonl(serializedData.size());
    std::string dataToSend;
    dataToSend.append(reinterpret_cast<const char*>(&messageLength), sizeof(messageLength));
    dataToSend.append(serializedData);
    
    return sendRaw(dataToSend);
}

bool ClientHandler::sendRaw(const std::string& data) {
    if (!connected) return false;
    
    ssize_t totalSent = 0;
    while (totalSent < static_cast<ssize_t>(data.size())) {
        ssize_t bytesSent = send(clientSocket, data.data() + totalSent, data.size() - totalSent, 0);
        if (bytesSent <= 0) {
            connected = false;
            return false;
        }
        totalSent += bytesSent;
    }
    return true;
}

void ClientHandler::handleRequest(const Message& msg) {
    server.broadcastMessage(msg);
}

void ClientHandler::handleResponse(const Message& msg) {
    server.broadcastMessage(msg);
}

void ClientHandler::handleCommand(const Message& msg) {
    server.broadcastMessage(msg);
}

void ClientHandler::handleNotification(const Message& msg) {
    server.broadcastMessage(msg);
}