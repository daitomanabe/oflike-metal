#include "ofxUdpManager.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <cstring>

struct ofxUdpManager::Impl {
    int socket_ = -1;
    struct sockaddr_in remoteAddr_;
    bool hasRemote_ = false;
    std::string error_;

    ~Impl() {
        close();
    }

    bool createSocket() {
        if (socket_ >= 0) {
            return true;
        }

        socket_ = ::socket(AF_INET, SOCK_DGRAM, 0);
        if (socket_ < 0) {
            error_ = "Failed to create socket: " + std::string(strerror(errno));
            return false;
        }

        // Set non-blocking
        int flags = fcntl(socket_, F_GETFL, 0);
        fcntl(socket_, F_SETFL, flags | O_NONBLOCK);

        return true;
    }

    bool connect(const std::string& host, uint16_t port) {
        if (!createSocket()) {
            return false;
        }

        // Resolve hostname
        struct hostent* server = gethostbyname(host.c_str());
        if (!server) {
            error_ = "Failed to resolve host: " + host;
            return false;
        }

        memset(&remoteAddr_, 0, sizeof(remoteAddr_));
        remoteAddr_.sin_family = AF_INET;
        memcpy(&remoteAddr_.sin_addr.s_addr, server->h_addr, server->h_length);
        remoteAddr_.sin_port = htons(port);
        hasRemote_ = true;

        error_.clear();
        return true;
    }

    bool bind(uint16_t port) {
        if (!createSocket()) {
            return false;
        }

        // Allow reuse
        int opt = 1;
        setsockopt(socket_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

        struct sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(port);

        if (::bind(socket_, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            error_ = "Failed to bind: " + std::string(strerror(errno));
            return false;
        }

        error_.clear();
        return true;
    }

    int send(const char* data, int length) {
        if (socket_ < 0) {
            error_ = "Socket not initialized";
            return -1;
        }
        if (!hasRemote_) {
            error_ = "No remote address set";
            return -1;
        }

        ssize_t sent = sendto(socket_, data, length, 0,
                              (struct sockaddr*)&remoteAddr_, sizeof(remoteAddr_));
        if (sent < 0) {
            error_ = "Send error: " + std::string(strerror(errno));
            return -1;
        }
        return static_cast<int>(sent);
    }

    int sendTo(const char* data, int length, const std::string& host, uint16_t port) {
        if (!createSocket()) {
            return -1;
        }

        struct hostent* server = gethostbyname(host.c_str());
        if (!server) {
            error_ = "Failed to resolve host: " + host;
            return -1;
        }

        struct sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        memcpy(&addr.sin_addr.s_addr, server->h_addr, server->h_length);
        addr.sin_port = htons(port);

        ssize_t sent = sendto(socket_, data, length, 0,
                              (struct sockaddr*)&addr, sizeof(addr));
        if (sent < 0) {
            error_ = "Send error: " + std::string(strerror(errno));
            return -1;
        }
        return static_cast<int>(sent);
    }

    int receiveFrom(char* buffer, int length, std::string& senderIP, uint16_t& senderPort) {
        if (socket_ < 0) {
            error_ = "Socket not initialized";
            return -1;
        }

        struct sockaddr_in senderAddr;
        socklen_t addrLen = sizeof(senderAddr);

        ssize_t received = recvfrom(socket_, buffer, length, 0,
                                    (struct sockaddr*)&senderAddr, &addrLen);
        if (received < 0) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                return 0;  // No data available
            }
            error_ = "Receive error: " + std::string(strerror(errno));
            return -1;
        }

        senderIP = inet_ntoa(senderAddr.sin_addr);
        senderPort = ntohs(senderAddr.sin_port);
        return static_cast<int>(received);
    }

    int receive(char* buffer, int length) {
        if (socket_ < 0) {
            error_ = "Socket not initialized";
            return -1;
        }

        ssize_t received = recv(socket_, buffer, length, 0);
        if (received < 0) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                return 0;  // No data available
            }
            error_ = "Receive error: " + std::string(strerror(errno));
            return -1;
        }
        return static_cast<int>(received);
    }

    void close() {
        if (socket_ >= 0) {
            ::close(socket_);
            socket_ = -1;
        }
        hasRemote_ = false;
    }

    bool isValid() const {
        return socket_ >= 0;
    }
};

ofxUdpManager::ofxUdpManager() : impl_(std::make_unique<Impl>()) {}
ofxUdpManager::~ofxUdpManager() = default;

ofxUdpManager::ofxUdpManager(ofxUdpManager&& other) noexcept = default;
ofxUdpManager& ofxUdpManager::operator=(ofxUdpManager&& other) noexcept = default;

bool ofxUdpManager::connect(const std::string& host, uint16_t port) {
    return impl_->connect(host, port);
}

bool ofxUdpManager::bind(uint16_t port) {
    return impl_->bind(port);
}

int ofxUdpManager::send(const char* data, int length) {
    return impl_->send(data, length);
}

int ofxUdpManager::sendTo(const char* data, int length, const std::string& host, uint16_t port) {
    return impl_->sendTo(data, length, host, port);
}

int ofxUdpManager::receiveFrom(char* buffer, int length, std::string& senderIP, uint16_t& senderPort) {
    return impl_->receiveFrom(buffer, length, senderIP, senderPort);
}

int ofxUdpManager::receive(char* buffer, int length) {
    return impl_->receive(buffer, length);
}

void ofxUdpManager::close() {
    impl_->close();
}

std::string ofxUdpManager::getError() const {
    return impl_->error_;
}

bool ofxUdpManager::isValid() const {
    return impl_->isValid();
}
