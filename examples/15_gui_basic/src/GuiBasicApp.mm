#include "GuiBasicApp.h"
#include <oflike/graphics/ofGraphics.h>
#include <oflike/utils/ofUtils.h>
#include <cmath>

#ifndef TWO_PI
#define TWO_PI 6.28318530717958647693f
#endif

void GuiBasicApp::setup() {
    // Set frame rate
    ofSetFrameRate(60);

    // Setup GUI panel
    gui.setup("Controls");

    // Add parameters to GUI
    gui.addSlider("Radius", radius, 10.0f, 300.0f);
    gui.addSlider("Resolution", resolution, 3, 128);
    gui.addToggle("Wireframe", wireframe);
    gui.addColor("Shape Color", shapeColor);
    gui.addButton("Reset", [this]() {
        // Reset all values to defaults
        radius = 100.0f;
        resolution = 32;
        wireframe = false;
        shapeColor = ofColor(255, 100, 100);
        infoText = "Values Reset!";
    });
    gui.addLabel("Info", infoText);

    // Initialize positions
    centerX = ofGetWidth() / 2.0f;
    centerY = ofGetHeight() / 2.0f;
}

void GuiBasicApp::update() {
    // Animate rotation
    angle += 0.02f;

    // Update info text
    infoText = "FPS: " + ofToString(static_cast<int>(ofGetFrameRate()));
}

void GuiBasicApp::draw() {
    // Dark background
    ofBackground(30);

    // Set drawing style based on GUI
    if (wireframe) {
        ofNoFill();
        ofSetLineWidth(2.0f);
    } else {
        ofFill();
    }

    // Set color from GUI
    ofSetColor(shapeColor);

    // Set circle resolution from GUI
    ofSetCircleResolution(resolution);

    // Draw circle at center
    ofDrawCircle(centerX, centerY, radius);

    // Draw rotating smaller circles around the main circle
    ofSetCircleResolution(32);
    for (int i = 0; i < 8; i++) {
        float a = angle + (i * TWO_PI / 8.0f);
        float x = centerX + cos(a) * (radius + 50.0f);
        float y = centerY + sin(a) * (radius + 50.0f);

        // Alternate colors
        if (i % 2 == 0) {
            ofSetColor(shapeColor.r, shapeColor.g, shapeColor.b, 150);
        } else {
            ofSetColor(shapeColor.r / 2, shapeColor.g / 2, shapeColor.b / 2, 150);
        }

        ofDrawCircle(x, y, 20);
    }

    // Draw crosshair at center
    ofSetColor(255, 255, 255, 100);
    ofSetLineWidth(1.0f);
    ofDrawLine(centerX - 10, centerY, centerX + 10, centerY);
    ofDrawLine(centerX, centerY - 10, centerX, centerY + 10);

    // Draw corner indicators
    ofNoFill();
    ofSetColor(100, 100, 100, 150);
    ofSetLineWidth(1.0f);

    // Corner rectangles
    ofDrawRectangle(10, 10, 30, 30);
    ofDrawRectangle(ofGetWidth() - 40, 10, 30, 30);
    ofDrawRectangle(10, ofGetHeight() - 40, 30, 30);
    ofDrawRectangle(ofGetWidth() - 40, ofGetHeight() - 40, 30, 30);
}

void GuiBasicApp::keyPressed(int key) {
    // macOS key codes
    enum {
        kVK_Space = 49,
        kVK_ANSI_R = 15,
        kVK_ANSI_Equal = 24,
        kVK_ANSI_Minus = 27
    };

    if (key == kVK_Space) {
        // Space: toggle wireframe
        wireframe = !wireframe;
    } else if (key == kVK_ANSI_R) {
        // R: randomize color
        shapeColor = ofColor(
            ofRandom(255),
            ofRandom(255),
            ofRandom(255)
        );
        infoText = "Color Randomized!";
    } else if (key == kVK_ANSI_Equal) {
        // +: increase radius
        radius = ofClamp(radius + 10.0f, 10.0f, 300.0f);
    } else if (key == kVK_ANSI_Minus) {
        // -: decrease radius
        radius = ofClamp(radius - 10.0f, 10.0f, 300.0f);
    }
}

void GuiBasicApp::keyReleased(int key) {
    (void)key;
}

void GuiBasicApp::mouseMoved(int x, int y) {
    (void)x; (void)y;
}

void GuiBasicApp::mouseDragged(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void GuiBasicApp::mousePressed(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void GuiBasicApp::mouseReleased(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void GuiBasicApp::mouseScrolled(int x, int y, float scrollX, float scrollY) {
    (void)x; (void)y; (void)scrollX; (void)scrollY;
}

void GuiBasicApp::windowResized(int w, int h) {
    // Recenter on window resize
    centerX = w / 2.0f;
    centerY = h / 2.0f;
}

extern "C" ofBaseApp* ofCreateApp() {
    return new GuiBasicApp();
}
