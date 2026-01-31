#pragma once

// Example 17: TCP Client
// Demonstrates TCP client functionality using ofxTcpClient

#include <oflike/ofApp.h>
#include <oflike/addons/ofxNetwork/ofxTcpClient.h>
#include <string>

class TcpClientApp : public ofBaseApp {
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
    ofxTcpClient client;
    std::string serverHost = "localhost";
    uint16_t serverPort = 8080;
    std::string messageToSend = "Hello from TCP Client!";
    std::string receivedData;
    bool connected = false;
    float lastSendTime = 0.0f;
    float sendInterval = 2.0f;
    int messageCount = 0;
};
