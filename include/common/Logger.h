#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>
#include <atomic>

enum class ComponentType;

class Logger {
private:
    std::ofstream logFile;
    std::mutex logMutex;
    std::string filename;
    std::atomic<bool> enabled{true};

    std::string getCurrentTimestamp();

public:
    Logger();
    ~Logger();
    
    void initialize();
    void shutdown();
    
    void logEvent(const std::string& event);
    void logMessage(ComponentType sender, ComponentType receiver, 
                   const std::string& messageType, const std::string& content);
    void logConnection(const std::string& clientInfo, bool connected);
    
    void consoleLog(const std::string& message);
    std::string getComponentString(ComponentType comp) const;
};

#endif