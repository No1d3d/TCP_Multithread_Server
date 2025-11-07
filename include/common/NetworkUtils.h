#ifndef NETWORKUTILS_H
#define NETWORKUTILS_H

#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

namespace NetworkUtils {

std::string getAddressString(const sockaddr_in& addr);
sockaddr_in createAddress(const std::string& ip, int port);
bool setSocketOptions(int socket);

} // namespace NetworkUtils

#endif // NETWORKUTILS_H