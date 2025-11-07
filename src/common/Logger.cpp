#include "common/Logger.h"
#include "common/Message.h"
#include <iostream>
#include <iomanip>
#include <ctime>
#include <sys/stat.h>
#include <sys/types.h>

std::string Logger::getComponentString(ComponentType comp) const {
    switch (comp) {
        case ComponentType::SERVER: return "SERVER";
        case ComponentType::CLIENT_TYPE_1: return "CLIENT_TYPE_1";
        case ComponentType::CLIENT_TYPE_2: return "CLIENT_TYPE_2";
        case ComponentType::CLIENT_TYPE_3: return "CLIENT_TYPE_3";
        case ComponentType::CLIENT_TYPE_4: return "CLIENT_TYPE_4";
        case ComponentType::CLIENT_TYPE_5: return "CLIENT_TYPE_5";
        default: return "UNKNOWN";
    }
}

Logger::Logger() {
    initialize();
}

Logger::~Logger() {
    shutdown();
}

void Logger::initialize() {
    std::time_t now = std::time(nullptr);
    std::tm* tm = std::localtime(&now);
    
    char buffer[80];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d_%H-%M-%S", tm);
    filename = "../logs/" + std::string(buffer) + "_log.log";
    
    mkdir("../logs", 0777);
    
    logFile.open(filename, std::ios::out | std::ios::app);
    if (!logFile.is_open()) {
        enabled = false;
        return;
    }
    
    logEvent("Logger initialized");
}

void Logger::shutdown() {
    if (logFile.is_open()) {
        logEvent("Logger shutting down");
        logFile.close();
    }
    enabled = false;
}

std::string Logger::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&in_time_t), "%Y/%m/%d_%H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return ss.str();
}

void Logger::logEvent(const std::string& event) {
    std::lock_guard<std::mutex> lock(logMutex);
    if (!enabled) return;
    
    std::string logEntry = getCurrentTimestamp() + " - " + event;
    if (logFile.is_open()) {
        logFile << logEntry << std::endl;
    }
    consoleLog(logEntry);
}

void Logger::logMessage(ComponentType sender, ComponentType receiver, 
                       const std::string& messageType, const std::string& content) {
    std::lock_guard<std::mutex> lock(logMutex);
    if (!enabled) return;
    
    std::string logEntry = getCurrentTimestamp() + " - " +
                         messageType + " - " +
                         getComponentString(sender) + " - " +
                         getComponentString(receiver) + " - " +
                         content;
    
    if (logFile.is_open()) {
        logFile << logEntry << std::endl;
    }
    consoleLog(logEntry);
}

void Logger::logConnection(const std::string& clientInfo, bool connected) {
    std::lock_guard<std::mutex> lock(logMutex);
    if (!enabled) return;
    
    std::string event = connected ? "CONNECTED" : "DISCONNECTED";
    std::string logEntry = getCurrentTimestamp() + " - CLIENT " + event + ": " + clientInfo;
    if (logFile.is_open()) {
        logFile << logEntry << std::endl;
    }
    consoleLog(logEntry);
}

void Logger::consoleLog(const std::string& message) {
    std::cout << message << std::endl;
}