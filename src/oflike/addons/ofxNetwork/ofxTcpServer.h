#pragma once

/// ofxTcpServer - TCP server for network communication
/// Compatible with openFrameworks ofxNetwork addon API

#include <string>
#include <memory>

/// TCP server class
class ofxTcpServer {
public:
    ofxTcpServer();
    ~ofxTcpServer();

    // Move semantics
    ofxTcpServer(ofxTcpServer&& other) noexcept;
    ofxTcpServer& operator=(ofxTcpServer&& other) noexcept;

    // Delete copy
    ofxTcpServer(const ofxTcpServer&) = delete;
    ofxTcpServer& operator=(const ofxTcpServer&) = delete;

    /// Set maximum number of clients
    void setMaxClients(int max);

    /// Start server on port
    /// @param port Port to listen on
    /// @return true if started
    bool setup(uint16_t port);

    /// Check if server is listening
    bool isListening() const;

    /// Wait for a client connection (non-blocking with timeout=0)
    /// @param timeoutMs Timeout in milliseconds (0 for non-blocking)
    /// @return true if a new client connected
    bool waitForClient(int timeoutMs = 0);

    /// Get number of connected clients
    int getNumClients() const;

    /// Check if specific client is connected
    bool isClientConnected(int index) const;

    /// Get client IP address
    std::string getClientIP(int index) const;

    /// Receive data from client
    /// @param index Client index
    /// @return Received data, or empty string
    std::string receive(int index);

    /// Send data to client
    /// @param index Client index
    /// @param data Data to send
    /// @return Bytes sent, or -1 on error
    int send(int index, const std::string& data);

    /// Send data to all clients
    void sendToAll(const std::string& data);

    /// Disconnect a client
    void disconnectClient(int index);

    /// Close server
    void close();

    /// Get last error
    std::string getError() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
