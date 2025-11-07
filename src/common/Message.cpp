#include "common/Message.h"
#include <sstream>

Message::Message() 
    : type(MessageType::REQUEST),
      sender(ComponentType::UNKNOWN),
      receiver(ComponentType::UNKNOWN) {
}

Message::Message(MessageType t, ComponentType s, ComponentType r, const std::string& c)
    : type(t),
      sender(s),
      receiver(r),
      content(c) {
}

std::string Message::serialize() const {
    std::ostringstream oss;
    oss << getTypeString() << " - " 
        << getComponentString(sender) << " - " 
        << getComponentString(receiver) << " - " 
        << content;
    return oss.str();
}

Message Message::deserialize(const std::string& data) {
    Message msg;
    
    size_t pos1 = data.find(" - ");
    if (pos1 == std::string::npos) return msg;
    
    size_t pos2 = data.find(" - ", pos1 + 3);
    if (pos2 == std::string::npos) return msg;
    
    size_t pos3 = data.find(" - ", pos2 + 3);
    if (pos3 == std::string::npos) return msg;
    
    std::string type_str = data.substr(0, pos1);
    std::string sender_str = data.substr(pos1 + 3, pos2 - pos1 - 3);
    std::string receiver_str = data.substr(pos2 + 3, pos3 - pos2 - 3);
    std::string content_str = data.substr(pos3 + 3);
    
    if (type_str == "REQUEST") msg.type = MessageType::REQUEST;
    else if (type_str == "RESPONSE") msg.type = MessageType::RESPONSE;
    else if (type_str == "COMMAND") msg.type = MessageType::COMMAND;
    else if (type_str == "SUCCESS") msg.type = MessageType::SUCCESS;
    else if (type_str == "FAIL") msg.type = MessageType::FAIL;
    else if (type_str == "NOTIFICATION") msg.type = MessageType::NOTIFICATION;
    else if (type_str == "TIMEOUT") msg.type = MessageType::TIMEOUT;
    
    if (sender_str == "SERVER") msg.sender = ComponentType::SERVER;
    else if (sender_str == "CLIENT_TYPE_1") msg.sender = ComponentType::CLIENT_TYPE_1;
    else if (sender_str == "CLIENT_TYPE_2") msg.sender = ComponentType::CLIENT_TYPE_2;
    else if (sender_str == "CLIENT_TYPE_3") msg.sender = ComponentType::CLIENT_TYPE_3;
    else if (sender_str == "CLIENT_TYPE_4") msg.sender = ComponentType::CLIENT_TYPE_4;
    else if (sender_str == "CLIENT_TYPE_5") msg.sender = ComponentType::CLIENT_TYPE_5;
    else msg.sender = ComponentType::UNKNOWN;
    
    if (receiver_str == "SERVER") msg.receiver = ComponentType::SERVER;
    else if (receiver_str == "CLIENT_TYPE_1") msg.receiver = ComponentType::CLIENT_TYPE_1;
    else if (receiver_str == "CLIENT_TYPE_2") msg.receiver = ComponentType::CLIENT_TYPE_2;
    else if (receiver_str == "CLIENT_TYPE_3") msg.receiver = ComponentType::CLIENT_TYPE_3;
    else if (receiver_str == "CLIENT_TYPE_4") msg.receiver = ComponentType::CLIENT_TYPE_4;
    else if (receiver_str == "CLIENT_TYPE_5") msg.receiver = ComponentType::CLIENT_TYPE_5;
    else msg.receiver = ComponentType::UNKNOWN;
    
    msg.content = content_str;
    
    return msg;
}

std::string Message::getTypeString() const {
    switch (type) {
        case MessageType::REQUEST: return "REQUEST";
        case MessageType::RESPONSE: return "RESPONSE";
        case MessageType::COMMAND: return "COMMAND";
        case MessageType::SUCCESS: return "SUCCESS";
        case MessageType::FAIL: return "FAIL";
        case MessageType::NOTIFICATION: return "NOTIFICATION";
        case MessageType::TIMEOUT: return "TIMEOUT";
        default: return "UNKNOWN";
    }
}

std::string Message::getComponentString(ComponentType comp) const {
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