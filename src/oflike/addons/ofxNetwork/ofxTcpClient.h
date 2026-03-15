#pragma once

/// ofxTcpClient - TCP client for network communication
/// Compatible with openFrameworks ofxNetwork addon API

#include <string>
#include <memory>

/// TCP client class
class ofxTcpClient {
public:
    ofxTcpClient();
    ~ofxTcpClient();

    // Move semantics
    ofxTcpClient(ofxTcpClient&& other) noexcept;
    ofxTcpClient& operator=(ofxTcpClient&& other) noexcept;

    // Delete copy
    ofxTcpClient(const ofxTcpClient&) = delete;
    ofxTcpClient& operator=(const ofxTcpClient&) = delete;

    /// Connect to a server
    /// @param host Server hostname or IP
    /// @param port Server port
    /// @return true if connected
    bool setup(const std::string& host, uint16_t port);

    /// Check if connected
    bool isConnected() const;

    /// Get remote IP address
    std::string getRemoteIP() const;

    /// Get remote port
    uint16_t getRemotePort() const;

    /// Send a message with delimiter
    /// @param message Message to send
    /// @param delimiter String delimiter (default newline)
    /// @return Bytes sent, or -1 on error
    int sendMessage(const std::string& message, const std::string& delimiter = "\n");

    /// Send raw bytes
    /// @param data Data buffer
    /// @param length Number of bytes
    /// @return Bytes sent, or -1 on error
    int send(const char* data, int length);

    /// Receive a message with delimiter
    /// @param delimiter String delimiter (default newline)
    /// @return Received message, or empty string
    std::string receiveMessage(const std::string& delimiter = "\n");

    /// Receive raw bytes
    /// @param buffer Buffer to fill
    /// @param length Max bytes to receive
    /// @return Bytes received, or -1 on error
    int receive(char* buffer, int length);

    /// Close connection
    void close();

    /// Get last error message
    std::string getError() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
