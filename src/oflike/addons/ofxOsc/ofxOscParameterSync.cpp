#include "ofxOscParameterSync.h"
#include <iostream>

ofxOscParameterSync::~ofxOscParameterSync() {
    if (running_) {
        receiver_.stop();
    }
}

bool ofxOscParameterSync::setup(const std::string& host, int sendPort, int receivePort) {
    bool senderOk = sender_.setup(host, sendPort);
    bool receiverOk = receiver_.setup(receivePort);

    if (receiverOk) {
        receiver_.start();
        running_ = true;
    }

    return senderOk && receiverOk;
}

void ofxOscParameterSync::add(ofParameter<float>& param, const std::string& address) {
    ParameterBinding binding;
    binding.address = address;
    binding.type = "float";
    binding.floatParam = &param;
    bindings_[address] = binding;

    // Add listener to send changes via OSC
    param.addListener([this, address](float& /*value*/) {
        send(address);
    });
}

void ofxOscParameterSync::add(ofParameter<int>& param, const std::string& address) {
    ParameterBinding binding;
    binding.address = address;
    binding.type = "int";
    binding.intParam = &param;
    bindings_[address] = binding;

    param.addListener([this, address](int& /*value*/) {
        send(address);
    });
}

void ofxOscParameterSync::add(ofParameter<bool>& param, const std::string& address) {
    ParameterBinding binding;
    binding.address = address;
    binding.type = "bool";
    binding.boolParam = &param;
    bindings_[address] = binding;

    param.addListener([this, address](bool& /*value*/) {
        send(address);
    });
}

void ofxOscParameterSync::update() {
    if (!running_) return;

    while (receiver_.hasWaitingMessages()) {
        ofxOscMessage msg;
        if (receiver_.getNextMessage(msg)) {
            processMessage(msg);
        }
    }
}

void ofxOscParameterSync::sendAll() {
    for (const auto& pair : bindings_) {
        sendParameter(pair.second);
    }
}

void ofxOscParameterSync::send(const std::string& address) {
    auto it = bindings_.find(address);
    if (it != bindings_.end()) {
        sendParameter(it->second);
    }
}

void ofxOscParameterSync::sendParameter(const ParameterBinding& binding) {
    ofxOscMessage msg;
    msg.setAddress(binding.address);

    if (binding.type == "float" && binding.floatParam) {
        msg.addFloatArg(binding.floatParam->get());
    } else if (binding.type == "int" && binding.intParam) {
        msg.addIntArg(binding.intParam->get());
    } else if (binding.type == "bool" && binding.boolParam) {
        msg.addBoolArg(binding.boolParam->get());
    }

    sender_.sendMessage(msg);
}

void ofxOscParameterSync::processMessage(const ofxOscMessage& msg) {
    std::string address = msg.getAddress();

    auto it = bindings_.find(address);
    if (it == bindings_.end()) {
        return;  // Unknown address
    }

    const ParameterBinding& binding = it->second;

    if (msg.getNumArgs() < 1) {
        return;  // No arguments
    }

    if (binding.type == "float" && binding.floatParam) {
        float value = msg.getArgAsFloat(0);
        binding.floatParam->set(value);
    } else if (binding.type == "int" && binding.intParam) {
        int value = msg.getArgAsInt32(0);
        binding.intParam->set(value);
    } else if (binding.type == "bool" && binding.boolParam) {
        bool value = msg.getArgAsBool(0);
        binding.boolParam->set(value);
    }
}
