#pragma once

/// ofxOscBundle - OSC bundle container
/// Compatible with openFrameworks ofxOsc addon

#include "ofxOscMessage.h"
#include <vector>

/// OSC bundle containing multiple messages
class ofxOscBundle {
public:
    ofxOscBundle() = default;
    ~ofxOscBundle() = default;

    /// Clear the bundle
    void clear() { messages_.clear(); }

    /// Add a message to the bundle
    void addMessage(const ofxOscMessage& message) {
        messages_.push_back(message);
    }

    /// Get the number of messages
    size_t getMessageCount() const { return messages_.size(); }

    /// Get message at index
    const ofxOscMessage& getMessageAt(size_t index) const {
        return messages_.at(index);
    }

    /// Access messages directly
    const std::vector<ofxOscMessage>& getMessages() const { return messages_; }

private:
    std::vector<ofxOscMessage> messages_;
};
