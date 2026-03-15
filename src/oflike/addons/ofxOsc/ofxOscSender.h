#pragma once

/// ofxOscSender - OSC message sender
/// Compatible with openFrameworks ofxOsc addon

#include "ofxOscMessage.h"
#include "ofxOscBundle.h"
#include <string>
#include <memory>

/// OSC sender using UDP
class ofxOscSender {
public:
    ofxOscSender();
    ~ofxOscSender();

    // Move semantics
    ofxOscSender(ofxOscSender&& other) noexcept;
    ofxOscSender& operator=(ofxOscSender&& other) noexcept;

    // Delete copy
    ofxOscSender(const ofxOscSender&) = delete;
    ofxOscSender& operator=(const ofxOscSender&) = delete;

    /// Setup the sender with host and port
    /// @param host Destination hostname or IP address
    /// @param port Destination UDP port
    /// @return true if setup succeeded
    bool setup(const std::string& host, int port);

    /// Clear the sender
    void clear();

    /// Send a single OSC message
    /// @param message The message to send
    void sendMessage(const ofxOscMessage& message);

    /// Send an OSC bundle (multiple messages)
    /// @param bundle The bundle to send
    void sendBundle(const ofxOscBundle& bundle);

    /// Get the host
    const std::string& getHost() const { return host_; }

    /// Get the port
    int getPort() const { return port_; }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;

    std::string host_;
    int port_ = 0;
};
