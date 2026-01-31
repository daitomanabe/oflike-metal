#pragma once

// Example 16: GUI Groups
// Demonstrates advanced ofxGui usage with parameter groups

#include <oflike/ofApp.h>
#include <oflike/types/ofColor.h>
#include <oflike/addons/ofxGui/ofxGui.h>

class GuiGroupsApp : public ofBaseApp {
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
    // GUI
    ofxPanel gui;
    ofxGuiGroup shapeGroup;
    ofxGuiGroup animationGroup;
    ofxGuiGroup renderingGroup;
    ofxGuiGroup colorsGroup;

    // Shape parameters
    float shapeRadius = 80.0f;
    int shapeResolution = 32;
    int shapeCount = 8;

    // Animation parameters
    float rotationSpeed = 1.0f;
    float orbitRadius = 120.0f;
    bool autoRotate = true;
    bool oscillate = false;

    // Rendering parameters
    bool wireframe = false;
    float lineWidth = 2.0f;
    int alphaValue = 255;
    bool showTrails = false;

    // Color parameters
    ofColor backgroundColor = ofColor(20, 20, 30);
    ofColor mainColor = ofColor(255, 100, 100);
    ofColor accentColor = ofColor(100, 200, 255);

    // Animation state
    float angle = 0.0f;
    float oscillation = 0.0f;
    float centerX = 0.0f;
    float centerY = 0.0f;
};
