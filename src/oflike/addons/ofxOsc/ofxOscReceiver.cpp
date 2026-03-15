#include "ofxOscReceiver.h"
#include "oscpack/ip/UdpSocket.h"
#include "oscpack/osc/OscReceivedElements.h"
#include "oscpack/osc/OscPacketListener.h"
#include <thread>
#include <mutex>
#include <queue>
#include <atomic>
#include <iostream>

class OscPacketHandler : public osc::OscPacketListener {
public:
    void ProcessMessage(const osc::ReceivedMessage& m, const IpEndpointName& /*remoteEndpoint*/) override {
        try {
            ofxOscMessage msg;
            msg.setAddress(m.AddressPattern());

            for (auto it = m.ArgumentsBegin(); it != m.ArgumentsEnd(); ++it) {
                if (it->IsInt32()) {
                    msg.addIntArg(it->AsInt32());
                } else if (it->IsInt64()) {
                    msg.addInt64Arg(it->AsInt64());
                } else if (it->IsFloat()) {
                    msg.addFloatArg(it->AsFloat());
                } else if (it->IsDouble()) {
                    msg.addDoubleArg(it->AsDouble());
                } else if (it->IsString()) {
                    msg.addStringArg(it->AsString());
                } else if (it->IsBool()) {
                    msg.addBoolArg(it->AsBool());
                }
            }

            std::lock_guard<std::mutex> lock(mutex_);
            messages_.push(msg);
        } catch (const osc::Exception& e) {
            std::cerr << "[ofxOscReceiver] Error parsing message: " << e.what() << std::endl;
        }
    }

    bool hasMessages() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return !messages_.empty();
    }

    bool getNextMessage(ofxOscMessage& msg) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (messages_.empty()) return false;
        msg = messages_.front();
        messages_.pop();
        return true;
    }

private:
    mutable std::mutex mutex_;
    std::queue<ofxOscMessage> messages_;
};

struct ofxOscReceiver::Impl {
    std::unique_ptr<UdpListeningReceiveSocket> socket;
    std::unique_ptr<OscPacketHandler> handler;
    std::unique_ptr<std::thread> listenerThread;
    std::atomic<bool> running{false};

    ~Impl() {
        stop();
    }

    void start() {
        if (running) return;
        if (!socket) return;

        running = true;
        listenerThread = std::make_unique<std::thread>([this]() {
            try {
                socket->Run();
            } catch (const std::exception& e) {
                std::cerr << "[ofxOscReceiver] Listener error: " << e.what() << std::endl;
            }
            running = false;
        });
    }

    void stop() {
        if (!running) return;
        running = false;
        if (socket) {
            socket->AsynchronousBreak();
        }
        if (listenerThread && listenerThread->joinable()) {
            listenerThread->join();
        }
        listenerThread.reset();
    }
};

ofxOscReceiver::ofxOscReceiver() : impl_(std::make_unique<Impl>()) {
}

ofxOscReceiver::~ofxOscReceiver() = default;

ofxOscReceiver::ofxOscReceiver(ofxOscReceiver&& other) noexcept
    : impl_(std::move(other.impl_))
    , port_(other.port_) {
    other.port_ = 0;
}

ofxOscReceiver& ofxOscReceiver::operator=(ofxOscReceiver&& other) noexcept {
    if (this != &other) {
        impl_ = std::move(other.impl_);
        port_ = other.port_;
        other.port_ = 0;
    }
    return *this;
}

bool ofxOscReceiver::setup(int port) {
    shutdown();

    port_ = port;
    impl_->handler = std::make_unique<OscPacketHandler>();

    try {
        impl_->socket = std::make_unique<UdpListeningReceiveSocket>(
            IpEndpointName(IpEndpointName::ANY_ADDRESS, port),
            impl_->handler.get()
        );
        std::cout << "[ofxOscReceiver] Setup complete: listening on port " << port << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[ofxOscReceiver] Setup failed: " << e.what() << std::endl;
        return false;
    }
}

void ofxOscReceiver::start() {
    impl_->start();
}

void ofxOscReceiver::stop() {
    impl_->stop();
}

void ofxOscReceiver::shutdown() {
    impl_->stop();
    impl_->socket.reset();
    impl_->handler.reset();
    port_ = 0;
}

bool ofxOscReceiver::hasWaitingMessages() const {
    if (!impl_->handler) return false;
    return impl_->handler->hasMessages();
}

bool ofxOscReceiver::getNextMessage(ofxOscMessage& message) {
    if (!impl_->handler) return false;
    return impl_->handler->getNextMessage(message);
}

bool ofxOscReceiver::isListening() const {
    return impl_->running;
}
