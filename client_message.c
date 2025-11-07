#include "client_message.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static MessageSendCallback send_callback = NULL;

void message_init(Message* msg, MessageType t, ComponentType s, ComponentType r, const char* content) {
    if (!msg) return;
    
    msg->type = t;
    msg->sender = s;
    msg->receiver = r;
    
    if (content) {
        msg->content = malloc(strlen(content) + 1);
        if (msg->content) {
            strcpy(msg->content, content);
        }
    } else {
        msg->content = NULL;
    }
}

void message_cleanup(Message* msg) {
    if (msg && msg->content) {
        free(msg->content);
        msg->content = NULL;
    }
}

char* message_serialize(const Message* msg) {
    if (!msg) return NULL;
    
    const char* type_str = message_get_type_string(msg->type);
    const char* sender_str = message_get_component_string(msg->sender);
    const char* receiver_str = message_get_component_string(msg->receiver);
    const char* content = msg->content ? msg->content : "";
    
    size_t buffer_size = strlen(type_str) + strlen(sender_str) + strlen(receiver_str) + strlen(content) + 12;
    char* buffer = malloc(buffer_size);
    if (!buffer) return NULL;
    
    snprintf(buffer, buffer_size, "%s - %s - %s - %s", type_str, sender_str, receiver_str, content);
    return buffer;
}

bool message_deserialize(Message* msg, const char* data) {
    if (!msg || !data) return false;
    
    char* data_copy = strdup(data);
    if (!data_copy) return false;
    
    char* token = strtok(data_copy, "-");
    if (token) {
        while (*token == ' ') token++;
        if (strcmp(token, "REQUEST") == 0) msg->type = MESSAGE_REQUEST;
        else if (strcmp(token, "RESPONSE") == 0) msg->type = MESSAGE_RESPONSE;
        else if (strcmp(token, "COMMAND") == 0) msg->type = MESSAGE_COMMAND;
        else if (strcmp(token, "SUCCESS") == 0) msg->type = MESSAGE_SUCCESS;
        else if (strcmp(token, "FAIL") == 0) msg->type = MESSAGE_FAIL;
        else if (strcmp(token, "NOTIFICATION") == 0) msg->type = MESSAGE_NOTIFICATION;
        else if (strcmp(token, "TIMEOUT") == 0) msg->type = MESSAGE_TIMEOUT;
        else msg->type = MESSAGE_REQUEST;
    }

    token = strtok(NULL, "-");
    if (token) {
        while (*token == ' ') token++;
        if (strstr(token, "SERVER")) msg->sender = SERVER;
        else if (strstr(token, "CLIENT_TYPE_1")) msg->sender = CLIENT_TYPE_1;
        else if (strstr(token, "CLIENT_TYPE_2")) msg->sender = CLIENT_TYPE_2;
        else if (strstr(token, "CLIENT_TYPE_3")) msg->sender = CLIENT_TYPE_3;
        else if (strstr(token, "CLIENT_TYPE_4")) msg->sender = CLIENT_TYPE_4;
        else if (strstr(token, "CLIENT_TYPE_5")) msg->sender = CLIENT_TYPE_5;
        else msg->sender = UNKNOWN;
    }
    
    token = strtok(NULL, "-");
    if (token) {
        while (*token == ' ') token++;
        if (strstr(token, "SERVER")) msg->receiver = SERVER;
        else if (strstr(token, "CLIENT_TYPE_1")) msg->receiver = CLIENT_TYPE_1;
        else if (strstr(token, "CLIENT_TYPE_2")) msg->receiver = CLIENT_TYPE_2;
        else if (strstr(token, "CLIENT_TYPE_3")) msg->receiver = CLIENT_TYPE_3;
        else if (strstr(token, "CLIENT_TYPE_4")) msg->receiver = CLIENT_TYPE_4;
        else if (strstr(token, "CLIENT_TYPE_5")) msg->receiver = CLIENT_TYPE_5;
        else msg->receiver = UNKNOWN;
    }
    
    token = strtok(NULL, "");
    if (token) {
        while (*token == ' ') token++;
        msg->content = malloc(strlen(token) + 1);
        if (msg->content) {
            strcpy(msg->content, token);
        }
    } else {
        msg->content = NULL;
    }
    
    free(data_copy);
    return true;
}

const char* message_get_type_string(MessageType type) {
    switch (type) {
        case MESSAGE_REQUEST: return "REQUEST";
        case MESSAGE_RESPONSE: return "RESPONSE";
        case MESSAGE_COMMAND: return "COMMAND";
        case MESSAGE_SUCCESS: return "SUCCESS";
        case MESSAGE_FAIL: return "FAIL";
        case MESSAGE_NOTIFICATION: return "NOTIFICATION";
        case MESSAGE_TIMEOUT: return "TIMEOUT";
        default: return "UNKNOWN";
    }
}

const char* message_get_component_string(ComponentType comp) {
    switch (comp) {
        case SERVER: return "SERVER";
        case CLIENT_TYPE_1: return "CLIENT_TYPE_1";
        case CLIENT_TYPE_2: return "CLIENT_TYPE_2";
        case CLIENT_TYPE_3: return "CLIENT_TYPE_3";
        case CLIENT_TYPE_4: return "CLIENT_TYPE_4";
        case CLIENT_TYPE_5: return "CLIENT_TYPE_5";
        default: return "UNKNOWN";
    }
}

void message_set_send_callback(MessageSendCallback callback) {
    send_callback = callback;
}

bool createAndSendMessage(MessageType type, ComponentType sender, ComponentType receiver, const char* content) {
    if (!send_callback) {
        return false;
    }
    
    Message msg;
    message_init(&msg, type, sender, receiver, content);
    
    bool result = send_callback(&msg);
    
    message_cleanup(&msg);
    
    return result;
}

char* message_create_data_content(const char* data_in_use, const char* message) {
    if (!data_in_use) data_in_use = "";
    if (!message) message = "";
    
    size_t len1 = strlen(data_in_use);
    size_t len2 = strlen(message);
    
    size_t total_len = len1 + len2 + 10;
    
    char* result = malloc(total_len);
    if (!result) return NULL;
    
    snprintf(result, total_len, "DATA: %s | %s", data_in_use, message);
    
    return result;
}

bool message_is_data_request(const Message* msg, char* data_buffer, size_t buffer_size) {
    if (msg->type != MESSAGE_REQUEST) {
        return false;
    }
    
    if (!msg->content) {
        return false;
    }
    
    if (strncmp(msg->content, "DATA ", 5) != 0) {
        return false;
    }
    
    const char* data_start = msg->content + 5;
    size_t data_length = strlen(data_start);
    
    if (data_length >= buffer_size) {
        data_length = buffer_size - 1;
    }
    
    strncpy(data_buffer, data_start, data_length);
    data_buffer[data_length] = '\0';
    
    return true;
}