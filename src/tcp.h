
#ifndef TCP_H
#define TCP_H

#include <string>

class TCPConnection {

public:
    TCPConnection() : sockfd(-1) {}
    ~TCPConnection();
    bool connect(const std::string& ip, int port);
    void close();
    int sock() const { return sockfd; }
    
private:
    int sockfd;
};

#endif
