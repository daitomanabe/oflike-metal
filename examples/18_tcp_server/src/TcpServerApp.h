#pragma once

// Example 18: TCP Server
// Demonstrates TCP server functionality using ofxTcpServer

#include <oflike/ofApp.h>
#include <oflike/addons/ofxNetwork/ofxTcpServer.h>
#include <vector>
#include <string>

class TcpServerApp : public ofBaseApp {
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
    ofxTcpServer server;
    uint16_t serverPort = 8080;
    int maxClients = 10;
    std::vector<std::string> lastMessages;
    int totalMessagesReceived = 0;
    float lastBroadcastTime = 0.0f;
    float broadcastInterval = 5.0f;
};
