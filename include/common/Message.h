#ifndef MESSAGE_H
#define MESSAGE_H

#include <string>

enum class MessageType {
    REQUEST,
    RESPONSE,
    COMMAND,
    SUCCESS,
    FAIL,
    NOTIFICATION,
    TIMEOUT
};

enum class ComponentType {
    SERVER,
    CLIENT_TYPE_1,
    CLIENT_TYPE_2,
    CLIENT_TYPE_3,
    CLIENT_TYPE_4,
    CLIENT_TYPE_5,
    UNKNOWN
};

struct Message {
    MessageType type;
    ComponentType sender;
    ComponentType receiver;
    std::string content;

    Message();
    Message(MessageType t, ComponentType s, ComponentType r, const std::string& c);
    
    std::string serialize() const;
    static Message deserialize(const std::string& data);
    
    std::string getTypeString() const;
    std::string getComponentString(ComponentType comp) const;
};

#endif