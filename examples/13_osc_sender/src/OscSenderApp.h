#pragma once

// Example 13: OSC Sender
// Demonstrates ofxOsc sender capabilities

#include <oflike/ofApp.h>
#include <oflike/addons/ofxOsc/ofxOscSender.h>
#include <string>

class OscSenderApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;

    void keyPressed(int key) override;
    void keyReleased(int key) override;
    void mouseMoved(int x, int y) override;
    void mouseDragged(int x, int y, int button) override;
    void mousePressed(int x, int y, int button) override;
    void mouseReleased(int x, int y, int button) override;
    void mouseScrolled(int x, int y, float scrollX, float scrollY) override;
    void windowResized(int w, int h) override;

private:
    ofxOscSender sender;
    float mouseXNormalized = 0.0f;
    float mouseYNormalized = 0.0f;
    int messageCount = 0;
};
