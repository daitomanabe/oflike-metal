#pragma once

/// ofxOscParameterSync - Bidirectional OSC parameter synchronization
/// Compatible with openFrameworks ofxOscParameterSync API

#include "ofxOscSender.h"
#include "ofxOscReceiver.h"
#include "../../types/ofParameter.h"
#include <string>
#include <map>
#include <memory>

/// OSC Parameter Sync for bidirectional parameter synchronization
class ofxOscParameterSync {
public:
    ofxOscParameterSync() = default;
    ~ofxOscParameterSync();

    /// Setup the sync with send and receive ports
    /// @param host Host to send to
    /// @param sendPort Port to send on
    /// @param receivePort Port to receive on
    /// @return true if setup succeeded
    bool setup(const std::string& host, int sendPort, int receivePort);

    /// Add a float parameter with OSC address
    void add(ofParameter<float>& param, const std::string& address);

    /// Add an int parameter with OSC address
    void add(ofParameter<int>& param, const std::string& address);

    /// Add a bool parameter with OSC address
    void add(ofParameter<bool>& param, const std::string& address);

    /// Update - process incoming OSC messages
    void update();

    /// Send all parameters
    void sendAll();

    /// Send a specific parameter
    void send(const std::string& address);

private:
    struct ParameterBinding {
        std::string address;
        std::string type;  // "float", "int", "bool"
        ofParameter<float>* floatParam = nullptr;
        ofParameter<int>* intParam = nullptr;
        ofParameter<bool>* boolParam = nullptr;
    };

    void sendParameter(const ParameterBinding& binding);
    void processMessage(const ofxOscMessage& msg);

    ofxOscSender sender_;
    ofxOscReceiver receiver_;
    std::map<std::string, ParameterBinding> bindings_;
    bool running_ = false;
};
