#pragma once

// Example 19: UDP Sender
// Demonstrates UDP sending functionality using ofxUdpManager

#include <oflike/ofApp.h>
#include <oflike/addons/ofxNetwork/ofxUdpManager.h>
#include <string>

class UdpSenderApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void exit() override;

    void keyPressed(int key) override;
    void keyReleased(int key) override;
    void mouseMoved(int x, int y) override;
    void mouseDragged(int x, int y, int button) override;
    void mousePressed(int x, int y, int button) override;
    void mouseReleased(int x, int y, int button) override;
    void mouseScrolled(int x, int y, float scrollX, float scrollY) override;
    void windowResized(int w, int h) override;

private:
    void sendMessage();

    ofxUdpManager udp;
    std::string remoteHost = "localhost";
    uint16_t remotePort = 9000;
    float lastSendTime = 0.0f;
    float sendInterval = 1.0f;
    int messageCount = 0;
    int totalBytesSent = 0;
    bool connected = false;
};
