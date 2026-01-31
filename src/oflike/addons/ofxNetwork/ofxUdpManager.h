#pragma once

/// ofxUdpManager - UDP communication manager
/// Compatible with openFrameworks ofxNetwork addon API

#include <string>
#include <memory>

/// UDP manager class for sending and receiving datagrams
class ofxUdpManager {
public:
    ofxUdpManager();
    ~ofxUdpManager();

    // Move semantics
    ofxUdpManager(ofxUdpManager&& other) noexcept;
    ofxUdpManager& operator=(ofxUdpManager&& other) noexcept;

    // Delete copy
    ofxUdpManager(const ofxUdpManager&) = delete;
    ofxUdpManager& operator=(const ofxUdpManager&) = delete;

    /// Connect to a remote host (for sending)
    /// @param host Remote hostname or IP
    /// @param port Remote port
    /// @return true if ready to send
    bool connect(const std::string& host, uint16_t port);

    /// Bind to a local port (for receiving)
    /// @param port Local port to bind
    /// @return true if bound
    bool bind(uint16_t port);

    /// Send data to connected host
    /// @param data Data buffer
    /// @param length Number of bytes
    /// @return Bytes sent, or -1 on error
    int send(const char* data, int length);

    /// Send data to specific host
    /// @param data Data buffer
    /// @param length Number of bytes
    /// @param host Remote host
    /// @param port Remote port
    /// @return Bytes sent, or -1 on error
    int sendTo(const char* data, int length, const std::string& host, uint16_t port);

    /// Receive data from any source
    /// @param buffer Buffer to fill
    /// @param length Max bytes to receive
    /// @param senderIP Will be filled with sender IP
    /// @param senderPort Will be filled with sender port
    /// @return Bytes received, 0 if no data, -1 on error
    int receiveFrom(char* buffer, int length, std::string& senderIP, uint16_t& senderPort);

    /// Receive data (without sender info)
    /// @param buffer Buffer to fill
    /// @param length Max bytes to receive
    /// @return Bytes received, 0 if no data, -1 on error
    int receive(char* buffer, int length);

    /// Close socket
    void close();

    /// Get last error
    std::string getError() const;

    /// Check if socket is valid
    bool isValid() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
