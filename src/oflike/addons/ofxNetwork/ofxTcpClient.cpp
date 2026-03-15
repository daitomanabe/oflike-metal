#include "ofxTcpClient.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <cstring>

struct ofxTcpClient::Impl {
    int socket_ = -1;
    std::string remoteIP_;
    uint16_t remotePort_ = 0;
    std::string error_;
    std::string receiveBuffer_;
    bool connected_ = false;

    ~Impl() {
        close();
    }

    bool connect(const std::string& host, uint16_t port) {
        close();

        socket_ = ::socket(AF_INET, SOCK_STREAM, 0);
        if (socket_ < 0) {
            error_ = "Failed to create socket: " + std::string(strerror(errno));
            return false;
        }

        // Resolve hostname
        struct hostent* server = gethostbyname(host.c_str());
        if (!server) {
            error_ = "Failed to resolve host: " + host;
            close();
            return false;
        }

        struct sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        memcpy(&addr.sin_addr.s_addr, server->h_addr, server->h_length);
        addr.sin_port = htons(port);

        if (::connect(socket_, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            error_ = "Failed to connect: " + std::string(strerror(errno));
            close();
            return false;
        }

        // Set non-blocking mode for receive
        int flags = fcntl(socket_, F_GETFL, 0);
        fcntl(socket_, F_SETFL, flags | O_NONBLOCK);

        remoteIP_ = inet_ntoa(addr.sin_addr);
        remotePort_ = port;
        connected_ = true;
        error_.clear();
        return true;
    }

    int send(const char* data, int length) {
        if (socket_ < 0 || !connected_) {
            error_ = "Not connected";
            return -1;
        }

        ssize_t sent = ::send(socket_, data, length, 0);
        if (sent < 0) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                return 0;
            }
            error_ = "Send error: " + std::string(strerror(errno));
            connected_ = false;
            return -1;
        }
        return static_cast<int>(sent);
    }

    int receive(char* buffer, int length) {
        if (socket_ < 0 || !connected_) {
            error_ = "Not connected";
            return -1;
        }

        ssize_t received = ::recv(socket_, buffer, length, 0);
        if (received < 0) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                return 0;
            }
            error_ = "Receive error: " + std::string(strerror(errno));
            connected_ = false;
            return -1;
        }
        if (received == 0) {
            // Connection closed
            connected_ = false;
            return 0;
        }
        return static_cast<int>(received);
    }

    std::string receiveMessage(const std::string& delimiter) {
        char buffer[4096];

        // Try to receive more data
        int received = receive(buffer, sizeof(buffer) - 1);
        if (received > 0) {
            buffer[received] = '\0';
            receiveBuffer_ += buffer;
        }

        // Look for delimiter
        size_t pos = receiveBuffer_.find(delimiter);
        if (pos != std::string::npos) {
            std::string message = receiveBuffer_.substr(0, pos);
            receiveBuffer_.erase(0, pos + delimiter.length());
            return message;
        }

        return "";
    }

    void close() {
        if (socket_ >= 0) {
            ::close(socket_);
            socket_ = -1;
        }
        connected_ = false;
        remoteIP_.clear();
        remotePort_ = 0;
        receiveBuffer_.clear();
    }

    bool isConnected() const {
        if (!connected_ || socket_ < 0) {
            return false;
        }

        // Check if socket is still valid
        int error = 0;
        socklen_t len = sizeof(error);
        int result = getsockopt(socket_, SOL_SOCKET, SO_ERROR, &error, &len);
        return (result == 0 && error == 0);
    }
};

ofxTcpClient::ofxTcpClient() : impl_(std::make_unique<Impl>()) {}
ofxTcpClient::~ofxTcpClient() = default;

ofxTcpClient::ofxTcpClient(ofxTcpClient&& other) noexcept = default;
ofxTcpClient& ofxTcpClient::operator=(ofxTcpClient&& other) noexcept = default;

bool ofxTcpClient::setup(const std::string& host, uint16_t port) {
    return impl_->connect(host, port);
}

bool ofxTcpClient::isConnected() const {
    return impl_->isConnected();
}

std::string ofxTcpClient::getRemoteIP() const {
    return impl_->remoteIP_;
}

uint16_t ofxTcpClient::getRemotePort() const {
    return impl_->remotePort_;
}

int ofxTcpClient::sendMessage(const std::string& message, const std::string& delimiter) {
    std::string data = message + delimiter;
    return impl_->send(data.c_str(), static_cast<int>(data.length()));
}

int ofxTcpClient::send(const char* data, int length) {
    return impl_->send(data, length);
}

std::string ofxTcpClient::receiveMessage(const std::string& delimiter) {
    return impl_->receiveMessage(delimiter);
}

int ofxTcpClient::receive(char* buffer, int length) {
    return impl_->receive(buffer, length);
}

void ofxTcpClient::close() {
    impl_->close();
}

std::string ofxTcpClient::getError() const {
    return impl_->error_;
}
