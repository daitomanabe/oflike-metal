#include "ofxOscSender.h"
#include "oscpack/ip/UdpSocket.h"
#include "oscpack/osc/OscOutboundPacketStream.h"
#include <iostream>
#include <cstring>

// Buffer size for OSC packets
static const int OSC_BUFFER_SIZE = 65536;

struct ofxOscSender::Impl {
    UdpTransmitSocket* socket = nullptr;
    char buffer[OSC_BUFFER_SIZE];

    Impl() {
        std::memset(buffer, 0, OSC_BUFFER_SIZE);
    }

    ~Impl() {
        if (socket) {
            delete socket;
            socket = nullptr;
        }
    }
};

ofxOscSender::ofxOscSender() : impl_(std::make_unique<Impl>()) {
}

ofxOscSender::~ofxOscSender() = default;

ofxOscSender::ofxOscSender(ofxOscSender&& other) noexcept
    : impl_(std::move(other.impl_))
    , host_(std::move(other.host_))
    , port_(other.port_) {
    other.port_ = 0;
}

ofxOscSender& ofxOscSender::operator=(ofxOscSender&& other) noexcept {
    if (this != &other) {
        impl_ = std::move(other.impl_);
        host_ = std::move(other.host_);
        port_ = other.port_;
        other.port_ = 0;
    }
    return *this;
}

bool ofxOscSender::setup(const std::string& host, int port) {
    clear();

    host_ = host;
    port_ = port;

    try {
        impl_->socket = new UdpTransmitSocket(IpEndpointName(host.c_str(), port));
        std::cout << "[ofxOscSender] Setup complete: " << host << ":" << port << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[ofxOscSender] Setup failed: " << e.what() << std::endl;
        return false;
    }
}

void ofxOscSender::clear() {
    if (impl_->socket) {
        delete impl_->socket;
        impl_->socket = nullptr;
    }
    host_.clear();
    port_ = 0;
}

void ofxOscSender::sendMessage(const ofxOscMessage& message) {
    if (!impl_->socket) {
        std::cerr << "[ofxOscSender] Cannot send: not connected" << std::endl;
        return;
    }

    try {
        osc::OutboundPacketStream p(impl_->buffer, OSC_BUFFER_SIZE);

        p << osc::BeginMessage(message.getAddress().c_str());

        for (const auto& arg : message.getArgs()) {
            switch (arg.getType()) {
                case ofxOscArgType::OFXOSC_TYPE_INT32:
                    p << arg.getInt();
                    break;
                case ofxOscArgType::OFXOSC_TYPE_INT64:
                    p << (osc::int64)arg.getInt64();
                    break;
                case ofxOscArgType::OFXOSC_TYPE_FLOAT:
                    p << arg.getFloat();
                    break;
                case ofxOscArgType::OFXOSC_TYPE_DOUBLE:
                    p << arg.getDouble();
                    break;
                case ofxOscArgType::OFXOSC_TYPE_STRING:
                    p << arg.getString().c_str();
                    break;
                case ofxOscArgType::OFXOSC_TYPE_TRUE:
                    p << true;
                    break;
                case ofxOscArgType::OFXOSC_TYPE_FALSE:
                    p << false;
                    break;
                default:
                    break;
            }
        }

        p << osc::EndMessage;

        impl_->socket->Send(p.Data(), p.Size());
    } catch (const std::exception& e) {
        std::cerr << "[ofxOscSender] Send failed: " << e.what() << std::endl;
    }
}

void ofxOscSender::sendBundle(const ofxOscBundle& bundle) {
    if (!impl_->socket) {
        std::cerr << "[ofxOscSender] Cannot send: not connected" << std::endl;
        return;
    }

    try {
        osc::OutboundPacketStream p(impl_->buffer, OSC_BUFFER_SIZE);

        p << osc::BeginBundle();

        for (const auto& message : bundle.getMessages()) {
            p << osc::BeginMessage(message.getAddress().c_str());

            for (const auto& arg : message.getArgs()) {
                switch (arg.getType()) {
                    case ofxOscArgType::OFXOSC_TYPE_INT32:
                        p << arg.getInt();
                        break;
                    case ofxOscArgType::OFXOSC_TYPE_INT64:
                        p << (osc::int64)arg.getInt64();
                        break;
                    case ofxOscArgType::OFXOSC_TYPE_FLOAT:
                        p << arg.getFloat();
                        break;
                    case ofxOscArgType::OFXOSC_TYPE_DOUBLE:
                        p << arg.getDouble();
                        break;
                    case ofxOscArgType::OFXOSC_TYPE_STRING:
                        p << arg.getString().c_str();
                        break;
                    case ofxOscArgType::OFXOSC_TYPE_TRUE:
                        p << true;
                        break;
                    case ofxOscArgType::OFXOSC_TYPE_FALSE:
                        p << false;
                        break;
                    default:
                        break;
                }
            }

            p << osc::EndMessage;
        }

        p << osc::EndBundle;

        impl_->socket->Send(p.Data(), p.Size());
    } catch (const std::exception& e) {
        std::cerr << "[ofxOscSender] Send bundle failed: " << e.what() << std::endl;
    }
}
