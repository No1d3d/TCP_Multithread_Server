#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
#include "client.h"
#include "client_message.h"

int client_socket = -1;
static pthread_t receiver_thread;
static volatile int receiver_running = 0;
static MessageCallback message_callback = NULL;

int connectClient() {
    struct sockaddr_in server_addr;
    
    client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket < 0) {
        perror("Socket creation failed");
        return -1;
    }
    
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    
    if (inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr) <= 0) {
        perror("Invalid address");
        close(client_socket);
        client_socket = -1;
        return -1;
    }
    
    printf("Attempting to connect to %s:%d...\n", SERVER_IP, SERVER_PORT);
    
    if (connect(client_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connection failed");
        close(client_socket);
        client_socket = -1;
        return -1;
    }
    
    printf("Connected to server successfully!\n");
    message_set_send_callback(sendMessageToServer);
    createAndSendMessage(MESSAGE_NOTIFICATION, UNKNOWN, UNKNOWN, "CONNECTED TO SERVER");
    startMessageReceiver();
    return 0;
}

void disconnectClient() {
    if (client_socket == -1) {
        printf("Not connected to server.\n");
        return;
    }
    stopMessageReceiver();
    sleep(1);
    createAndSendMessage(MESSAGE_NOTIFICATION, UNKNOWN, UNKNOWN, "DISCONNECTED FROM SERVER");
    sleep(1);
    close(client_socket);
    client_socket = -1;
    printf("Disconnected from server.\n");
}

int initClient() {
    printf("Initializing client...\n");
    return connectClient();
}

void deleteClient() {
    printf("Deleting client...\n");
    disconnectClient();
}

bool sendMessageToServer(const Message* msg) {
    if (client_socket == -1) {
        return false;
    }
    
    if (!msg) {
        return false;
    }
    
    char* serialized_msg = message_serialize(msg);
    if (!serialized_msg) {
        return false;
    }
    
    size_t msg_length = strlen(serialized_msg);
    
    uint32_t net_length = htonl((uint32_t)msg_length);
    ssize_t bytes_sent = send(client_socket, &net_length, sizeof(net_length), 0);
    
    if (bytes_sent != sizeof(net_length)) {
        free(serialized_msg);
        return false;
    }
    
    bytes_sent = send(client_socket, serialized_msg, msg_length, 0);
    
    if (bytes_sent != (ssize_t)msg_length) {
        free(serialized_msg);
        return false;
    }
    
    free(serialized_msg);
    return true;
}

bool receiveMessageFromServer(Message* msg) {
    if (client_socket == -1 || !msg) {
        return false;
    }
    
    uint32_t network_length = 0;
    ssize_t bytes_received = recv(client_socket, &network_length, sizeof(network_length), MSG_WAITALL);
    
    if (bytes_received != sizeof(network_length)) {
        if (bytes_received == 0) {
            printf("Server closed connection\n");
        } else {
            perror("Failed to receive message length");
        }
        return false;
    }
    
    uint32_t message_length = ntohl(network_length);
    
    if (message_length == 0 || message_length > MAX_MESSAGE_SIZE) {
        printf("Invalid message length: %u\n", message_length);
        return false;
    }
    
    char* buffer = malloc(message_length + 1);
    if (!buffer) {
        perror("Failed to allocate buffer");
        return false;
    }
    
    size_t total_received = 0;
    while (total_received < message_length) {
        bytes_received = recv(client_socket, buffer + total_received, message_length - total_received, 0);
        if (bytes_received <= 0) {
            free(buffer);
            if (bytes_received == 0) {
                printf("Server closed connection\n");
            } else {
                perror("Failed to receive message data");
            }
            return false;
        }
        total_received += bytes_received;
    }
    
    buffer[message_length] = '\0';
    
    bool result = message_deserialize(msg, buffer);
    free(buffer);
    
    return result;
}

static void* messageReceiverThread(void* arg) {
    Message msg;
    
    while (receiver_running && client_socket != -1) {
        if (receiveMessageFromServer(&msg)) {
            if (message_callback) {
                message_callback(&msg);
            }
            
            message_cleanup(&msg);
        } else {
            if (receiver_running) {
                printf("Connection to server lost\n");
                receiver_running = 0;
            }
            break;
        }
    }
    
    return NULL;
}

void startMessageReceiver() {
    if (receiver_running || client_socket == -1) {
        return;
    }
    
    receiver_running = 1;
    if (pthread_create(&receiver_thread, NULL, messageReceiverThread, NULL) != 0) {
        perror("Failed to create receiver thread");
        receiver_running = 0;
    } else {
        printf("Message receiver started\n");
    }
}

void stopMessageReceiver() {
    if (receiver_running) {
        receiver_running = 0;
        
        if (client_socket != -1) {
            shutdown(client_socket, SHUT_RDWR);
        }
        
        pthread_join(receiver_thread, NULL);
        printf("Message receiver stopped\n");
    }
}

void setMessageCallback(MessageCallback callback) {
    message_callback = callback;
}

void handleReceivedMessage(const Message* msg) {
    if (!msg) return;
    
    printf("Received message: %s - %s - %s - %s\n",
           message_get_type_string(msg->type),
           message_get_component_string(msg->sender),
           message_get_component_string(msg->receiver),
           msg->content ? msg->content : "");
    
    char data[BUFFER_SIZE];
    if (message_is_paging_request(msg, data, sizeof(data))) {
        printf("DATA REQUEST: %s\n", data);
        
        char ack_content[64];
        snprintf(ack_content, sizeof(ack_content), "DATA_ACK %s", data);
        createAndSendMessage(MESSAGE_RESPONSE, UNKNOWN, UNKNOWN, ack_content);
    }
}