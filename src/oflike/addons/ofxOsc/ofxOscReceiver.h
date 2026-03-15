#pragma once

/// ofxOscReceiver - OSC message receiver
/// Compatible with openFrameworks ofxOsc addon

#include "ofxOscMessage.h"
#include <string>
#include <memory>

/// OSC receiver using UDP
class ofxOscReceiver {
public:
    ofxOscReceiver();
    ~ofxOscReceiver();

    // Move semantics
    ofxOscReceiver(ofxOscReceiver&& other) noexcept;
    ofxOscReceiver& operator=(ofxOscReceiver&& other) noexcept;

    // Delete copy
    ofxOscReceiver(const ofxOscReceiver&) = delete;
    ofxOscReceiver& operator=(const ofxOscReceiver&) = delete;

    /// Setup the receiver with a port
    /// @param port UDP port to listen on
    /// @return true if setup succeeded
    bool setup(int port);

    /// Start the receiver thread
    void start();

    /// Stop the receiver thread
    void stop();

    /// Shutdown and cleanup
    void shutdown();

    /// Check if there are waiting messages
    /// @return true if there are messages to process
    bool hasWaitingMessages() const;

    /// Get the next waiting message
    /// @param message Reference to fill with the next message
    /// @return true if a message was retrieved
    bool getNextMessage(ofxOscMessage& message);

    /// Get the port
    int getPort() const { return port_; }

    /// Check if running
    bool isListening() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;

    int port_ = 0;
};
