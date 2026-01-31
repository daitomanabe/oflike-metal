#pragma once

// Example 15: GUI Basic
// Demonstrates basic ofxGui usage with SwiftUI

#include <oflike/ofApp.h>
#include <oflike/types/ofColor.h>
#include <oflike/addons/ofxGui/ofxGui.h>
#include <string>

class GuiBasicApp : public ofBaseApp {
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
    // GUI panel
    ofxPanel gui;

    // Parameters controlled by GUI
    float radius = 100.0f;
    int resolution = 32;
    bool wireframe = false;
    ofColor shapeColor = ofColor(255, 100, 100);
    std::string infoText = "GUI Basic Example";

    // Animation
    float angle = 0.0f;
    float centerX = 0.0f;
    float centerY = 0.0f;
};
