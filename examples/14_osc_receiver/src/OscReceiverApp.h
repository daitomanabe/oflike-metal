#pragma once

// Example 14: OSC Receiver
// Demonstrates ofxOsc receiver capabilities

#include <oflike/ofApp.h>
#include <oflike/addons/ofxOsc/ofxOscReceiver.h>
#include <vector>
#include <string>

class OscReceiverApp : public ofBaseApp {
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
    void addMessage(const std::string& msg);

    ofxOscReceiver receiver;
    float mouseX = 0.5f;
    float mouseY = 0.5f;
    int messageCount = 0;

    std::vector<std::string> recentMessages;
    const int maxMessages = 10;
};
