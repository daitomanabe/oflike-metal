#include "ofxTcpServer.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <cstring>
#include <vector>
#include <poll.h>

struct ClientInfo {
    int socket = -1;
    std::string ip;
    std::string receiveBuffer;
};

struct ofxTcpServer::Impl {
    int serverSocket_ = -1;
    std::vector<ClientInfo> clients_;
    int maxClients_ = 10;
    std::string error_;
    bool listening_ = false;

    ~Impl() {
        close();
    }

    bool setup(uint16_t port) {
        close();

        serverSocket_ = ::socket(AF_INET, SOCK_STREAM, 0);
        if (serverSocket_ < 0) {
            error_ = "Failed to create socket: " + std::string(strerror(errno));
            return false;
        }

        // Allow reuse
        int opt = 1;
        setsockopt(serverSocket_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

        struct sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(port);

        if (::bind(serverSocket_, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            error_ = "Failed to bind: " + std::string(strerror(errno));
            close();
            return false;
        }

        if (::listen(serverSocket_, maxClients_) < 0) {
            error_ = "Failed to listen: " + std::string(strerror(errno));
            close();
            return false;
        }

        // Set non-blocking
        int flags = fcntl(serverSocket_, F_GETFL, 0);
        fcntl(serverSocket_, F_SETFL, flags | O_NONBLOCK);

        clients_.resize(maxClients_);
        listening_ = true;
        error_.clear();
        return true;
    }

    bool waitForClient(int timeoutMs) {
        if (serverSocket_ < 0 || !listening_) {
            return false;
        }

        struct pollfd pfd;
        pfd.fd = serverSocket_;
        pfd.events = POLLIN;

        int result = poll(&pfd, 1, timeoutMs);
        if (result <= 0) {
            return false;
        }

        struct sockaddr_in clientAddr;
        socklen_t addrLen = sizeof(clientAddr);
        int clientSocket = ::accept(serverSocket_, (struct sockaddr*)&clientAddr, &addrLen);

        if (clientSocket < 0) {
            if (errno != EWOULDBLOCK && errno != EAGAIN) {
                error_ = "Accept error: " + std::string(strerror(errno));
            }
            return false;
        }

        // Set non-blocking
        int flags = fcntl(clientSocket, F_GETFL, 0);
        fcntl(clientSocket, F_SETFL, flags | O_NONBLOCK);

        // Find available slot
        for (size_t i = 0; i < clients_.size(); ++i) {
            if (clients_[i].socket < 0) {
                clients_[i].socket = clientSocket;
                clients_[i].ip = inet_ntoa(clientAddr.sin_addr);
                clients_[i].receiveBuffer.clear();
                return true;
            }
        }

        // No room, close
        ::close(clientSocket);
        return false;
    }

    int getNumClients() const {
        int count = 0;
        for (const auto& client : clients_) {
            if (client.socket >= 0) {
                count++;
            }
        }
        return count;
    }

    bool isClientConnected(int index) const {
        if (index < 0 || index >= static_cast<int>(clients_.size())) {
            return false;
        }
        return clients_[index].socket >= 0;
    }

    std::string getClientIP(int index) const {
        if (index < 0 || index >= static_cast<int>(clients_.size())) {
            return "";
        }
        return clients_[index].ip;
    }

    std::string receive(int index) {
        if (!isClientConnected(index)) {
            return "";
        }

        char buffer[4096];
        ssize_t received = ::recv(clients_[index].socket, buffer, sizeof(buffer) - 1, 0);

        if (received > 0) {
            buffer[received] = '\0';
            clients_[index].receiveBuffer += buffer;
        } else if (received == 0) {
            // Connection closed
            disconnectClient(index);
            return "";
        } else if (errno != EWOULDBLOCK && errno != EAGAIN) {
            disconnectClient(index);
            return "";
        }

        // Return complete lines
        size_t pos = clients_[index].receiveBuffer.find('\n');
        if (pos != std::string::npos) {
            std::string message = clients_[index].receiveBuffer.substr(0, pos);
            clients_[index].receiveBuffer.erase(0, pos + 1);
            // Remove \r if present
            if (!message.empty() && message.back() == '\r') {
                message.pop_back();
            }
            return message;
        }

        return "";
    }

    int send(int index, const std::string& data) {
        if (!isClientConnected(index)) {
            return -1;
        }

        ssize_t sent = ::send(clients_[index].socket, data.c_str(), data.length(), 0);
        if (sent < 0) {
            if (errno != EWOULDBLOCK && errno != EAGAIN) {
                disconnectClient(index);
            }
            return -1;
        }
        return static_cast<int>(sent);
    }

    void sendToAll(const std::string& data) {
        for (size_t i = 0; i < clients_.size(); ++i) {
            if (clients_[i].socket >= 0) {
                send(static_cast<int>(i), data);
            }
        }
    }

    void disconnectClient(int index) {
        if (index >= 0 && index < static_cast<int>(clients_.size()) && clients_[index].socket >= 0) {
            ::close(clients_[index].socket);
            clients_[index].socket = -1;
            clients_[index].ip.clear();
            clients_[index].receiveBuffer.clear();
        }
    }

    void close() {
        for (size_t i = 0; i < clients_.size(); ++i) {
            disconnectClient(static_cast<int>(i));
        }
        if (serverSocket_ >= 0) {
            ::close(serverSocket_);
            serverSocket_ = -1;
        }
        listening_ = false;
    }
};

ofxTcpServer::ofxTcpServer() : impl_(std::make_unique<Impl>()) {}
ofxTcpServer::~ofxTcpServer() = default;

ofxTcpServer::ofxTcpServer(ofxTcpServer&& other) noexcept = default;
ofxTcpServer& ofxTcpServer::operator=(ofxTcpServer&& other) noexcept = default;

void ofxTcpServer::setMaxClients(int max) {
    impl_->maxClients_ = max;
}

bool ofxTcpServer::setup(uint16_t port) {
    return impl_->setup(port);
}

bool ofxTcpServer::isListening() const {
    return impl_->listening_;
}

bool ofxTcpServer::waitForClient(int timeoutMs) {
    return impl_->waitForClient(timeoutMs);
}

int ofxTcpServer::getNumClients() const {
    return impl_->getNumClients();
}

bool ofxTcpServer::isClientConnected(int index) const {
    return impl_->isClientConnected(index);
}

std::string ofxTcpServer::getClientIP(int index) const {
    return impl_->getClientIP(index);
}

std::string ofxTcpServer::receive(int index) {
    return impl_->receive(index);
}

int ofxTcpServer::send(int index, const std::string& data) {
    return impl_->send(index, data);
}

void ofxTcpServer::sendToAll(const std::string& data) {
    impl_->sendToAll(data);
}

void ofxTcpServer::disconnectClient(int index) {
    impl_->disconnectClient(index);
}

void ofxTcpServer::close() {
    impl_->close();
}

std::string ofxTcpServer::getError() const {
    return impl_->error_;
}
