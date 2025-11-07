#ifndef CLIENT_MESSAGE_H
#define CLIENT_MESSAGE_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    MESSAGE_REQUEST,
    MESSAGE_RESPONSE,
    MESSAGE_COMMAND,
    MESSAGE_SUCCESS,
    MESSAGE_FAIL,
    MESSAGE_NOTIFICATION,
    MESSAGE_TIMEOUT
} MessageType;

typedef enum {
    SERVER,
    CLIENT_TYPE_1,
    CLIENT_TYPE_2,
    CLIENT_TYPE_3,
    CLIENT_TYPE_4,
    CLIENT_TYPE_5,
    UNKNOWN
} ComponentType;

typedef struct Message {
    MessageType type;
    ComponentType sender;
    ComponentType receiver;
    char* content;
} Message;

typedef bool (*MessageSendCallback)(const Message* msg);

void message_init(Message* msg, MessageType t, ComponentType s, ComponentType r, const char* content);
void message_cleanup(Message* msg);
char* message_serialize(const Message* msg);
bool message_deserialize(Message* msg, const char* data);
const char* message_get_type_string(MessageType type);
const char* message_get_component_string(ComponentType comp);
bool createAndSendMessage(MessageType type, ComponentType sender, ComponentType receiver, const char* content);
void message_set_send_callback(MessageSendCallback callback);
char* message_create_data_content(const char* data_in_use, const char* message);
bool message_is_data_request(const Message* msg, char* data_buffer, size_t buffer_size);

#endif