#ifndef CLIENT_H
#define CLIENT_H

#include <stdbool.h>

#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 4200
#define BUFFER_SIZE 1024
#define MAX_MESSAGE_SIZE 4096

typedef struct Message Message;

typedef void (*MessageCallback)(const Message* msg);

int initClient();
void deleteClient();
int connectClient();
void disconnectClient();
bool sendMessageToServer(const Message* msg);

bool receiveMessageFromServer(Message* msg);
void startMessageReceiver();
void stopMessageReceiver();
void setMessageCallback(MessageCallback callback);

extern int client_socket;

#endif