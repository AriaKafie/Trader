
#include "tcp.h"

#include <arpa/inet.h>
#include <cstring>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

void TCPConnection::close() {
    if (sockfd >= 0)
        ::close(sockfd);
    sockfd = -1;
}

TCPConnection::~TCPConnection() {
    close();
}

bool TCPConnection::connect(const std::string& ip, int port) {
    
    // Create an IPv4 TCP socket
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    
    if (sockfd < 0)
        return false;

    // Configure the destination IP and port
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    if (inet_pton(AF_INET, ip.c_str(), &server_addr.sin_addr) <= 0) {
        close();
        return false;
    }

    // Connect to the target server
    if (::connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        close();
        return false;
    }

    return true;
}
