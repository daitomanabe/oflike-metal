#pragma once

/// Example 20: UDP Receiver
/// Demonstrates UDP receiving functionality using ofxUdpManager

#include <oflike/ofApp.h>
#include <oflike/addons/ofxNetwork/ofxUdpManager.h>
#include <vector>
#include <deque>
#include <string>

struct ReceivedMessage {
    std::string message;
    std::string senderIP;
    uint16_t senderPort;
    float timestamp;
};

class UdpReceiverApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void exit() override;

private:
    ofxUdpManager udp;
    uint16_t listenPort = 9000;
    std::deque<ReceivedMessage> messages;
    int maxMessages = 10;
    int totalMessagesReceived = 0;
    int totalBytesReceived = 0;
    bool bound = false;
    float lastReceiveTime = 0.0f;
};
