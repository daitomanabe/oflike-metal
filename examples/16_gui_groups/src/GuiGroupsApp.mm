#include "GuiGroupsApp.h"
#include <oflike/graphics/ofGraphics.h>
#include <oflike/utils/ofUtils.h>
#include <cmath>

#ifndef TWO_PI
#define TWO_PI 6.28318530717958647693f
#endif

void GuiGroupsApp::setup() {
    // Set frame rate
    ofSetFrameRate(60);

    // Setup main GUI panel
    gui.setup("Advanced Controls");

    // Setup groups
    shapeGroup.setName("Shape");
    animationGroup.setName("Animation");
    renderingGroup.setName("Rendering");
    colorsGroup.setName("Colors");

    // Add parameters to Shape group
    shapeGroup.addSlider("Radius", shapeRadius, 20.0f, 200.0f);
    shapeGroup.addSlider("Resolution", shapeResolution, 3, 128);
    shapeGroup.addSlider("Count", shapeCount, 1, 16);
    shapeGroup.addButton("Randomize", [this]() {
        shapeRadius = ofRandom(20.0f, 200.0f);
        shapeResolution = static_cast<int>(ofRandom(8, 64));
        shapeCount = static_cast<int>(ofRandom(3, 12));
    });

    // Add parameters to Animation group
    animationGroup.addSlider("Rotation Speed", rotationSpeed, 0.0f, 5.0f);
    animationGroup.addSlider("Orbit Radius", orbitRadius, 50.0f, 300.0f);
    animationGroup.addToggle("Auto Rotate", autoRotate);
    animationGroup.addToggle("Oscillate", oscillate);
    animationGroup.addButton("Reset Animation", [this]() {
        angle = 0.0f;
        oscillation = 0.0f;
        rotationSpeed = 1.0f;
    });

    // Add parameters to Rendering group
    renderingGroup.addToggle("Wireframe", wireframe);
    renderingGroup.addSlider("Line Width", lineWidth, 1.0f, 10.0f);
    renderingGroup.addSlider("Alpha", alphaValue, 0, 255);
    renderingGroup.addToggle("Show Trails", showTrails);

    // Add parameters to Colors group
    colorsGroup.addColor("Background", backgroundColor);
    colorsGroup.addColor("Main Color", mainColor);
    colorsGroup.addColor("Accent Color", accentColor);
    colorsGroup.addButton("Randomize Colors", [this]() {
        backgroundColor = ofColor(ofRandom(50), ofRandom(50), ofRandom(50));
        mainColor = ofColor(ofRandom(255), ofRandom(255), ofRandom(255));
        accentColor = ofColor(ofRandom(255), ofRandom(255), ofRandom(255));
    });

    // Add groups to panel
    gui.add(shapeGroup);
    gui.add(animationGroup);
    gui.add(renderingGroup);
    gui.add(colorsGroup);

    // Initialize positions
    centerX = ofGetWidth() / 2.0f;
    centerY = ofGetHeight() / 2.0f;
}

void GuiGroupsApp::update() {
    // Update animation
    if (autoRotate) {
        angle += 0.01f * rotationSpeed;
    }

    if (oscillate) {
        oscillation += 0.05f * rotationSpeed;
    }
}

void GuiGroupsApp::draw() {
    // Set background color from GUI
    ofBackground(backgroundColor);

    // Apply rendering settings
    if (wireframe) {
        ofNoFill();
        ofSetLineWidth(lineWidth);
    } else {
        ofFill();
    }

    // Calculate oscillation offset
    float oscOffset = oscillate ? sin(oscillation) * 30.0f : 0.0f;

    // Set circle resolution
    ofSetCircleResolution(shapeResolution);

    // Draw center shape
    ofColor centerColor = mainColor;
    centerColor.a = alphaValue;
    ofSetColor(centerColor);
    ofDrawCircle(centerX, centerY, shapeRadius + oscOffset);

    // Draw orbiting shapes
    for (int i = 0; i < shapeCount; i++) {
        float a = angle + (i * TWO_PI / shapeCount);
        float x = centerX + cos(a) * orbitRadius;
        float y = centerY + sin(a) * orbitRadius;

        // Alternate between main and accent colors
        ofColor shapeColor = (i % 2 == 0) ? mainColor : accentColor;
        shapeColor.a = alphaValue;
        ofSetColor(shapeColor);

        float size = shapeRadius * 0.3f + oscOffset * 0.5f;
        ofDrawCircle(x, y, size);

        // Draw connecting lines if not in wireframe mode
        if (!wireframe && showTrails) {
            ofSetColor(shapeColor.r, shapeColor.g, shapeColor.b, alphaValue / 3);
            ofSetLineWidth(1.0f);
            ofDrawLine(centerX, centerY, x, y);
        }
    }

    // Draw orbit circle
    if (showTrails) {
        ofNoFill();
        ofSetColor(mainColor.r / 2, mainColor.g / 2, mainColor.b / 2, 100);
        ofSetLineWidth(1.0f);
        ofDrawCircle(centerX, centerY, orbitRadius);
    }

    // Draw center crosshair
    ofSetColor(255, 255, 255, 50);
    ofSetLineWidth(1.0f);
    ofDrawLine(centerX - 15, centerY, centerX + 15, centerY);
    ofDrawLine(centerX, centerY - 15, centerX, centerY + 15);

    // Draw corner frame
    ofNoFill();
    ofSetColor(accentColor.r, accentColor.g, accentColor.b, 80);
    ofSetLineWidth(2.0f);
    float frameSize = 40.0f;
    float margin = 20.0f;

    // Top-left corner
    ofDrawLine(margin, margin, margin + frameSize, margin);
    ofDrawLine(margin, margin, margin, margin + frameSize);

    // Top-right corner
    ofDrawLine(ofGetWidth() - margin - frameSize, margin, ofGetWidth() - margin, margin);
    ofDrawLine(ofGetWidth() - margin, margin, ofGetWidth() - margin, margin + frameSize);

    // Bottom-left corner
    ofDrawLine(margin, ofGetHeight() - margin - frameSize, margin, ofGetHeight() - margin);
    ofDrawLine(margin, ofGetHeight() - margin, margin + frameSize, ofGetHeight() - margin);

    // Bottom-right corner
    ofDrawLine(ofGetWidth() - margin - frameSize, ofGetHeight() - margin, ofGetWidth() - margin, ofGetHeight() - margin);
    ofDrawLine(ofGetWidth() - margin, ofGetHeight() - margin - frameSize, ofGetWidth() - margin, ofGetHeight() - margin);
}

void GuiGroupsApp::keyPressed(int key) {
    // macOS key codes
    enum {
        kVK_Space = 49,
        kVK_ANSI_W = 13,
        kVK_ANSI_T = 17,
        kVK_ANSI_O = 31,
        kVK_ANSI_R = 15,
        kVK_ANSI_Equal = 24,
        kVK_ANSI_Minus = 27
    };

    if (key == kVK_Space) {
        // Space: toggle auto-rotate
        autoRotate = !autoRotate;
    } else if (key == kVK_ANSI_W) {
        // W: toggle wireframe
        wireframe = !wireframe;
    } else if (key == kVK_ANSI_T) {
        // T: toggle trails
        showTrails = !showTrails;
    } else if (key == kVK_ANSI_O) {
        // O: toggle oscillation
        oscillate = !oscillate;
    } else if (key == kVK_ANSI_R) {
        // R: randomize all
        shapeRadius = ofRandom(20.0f, 200.0f);
        shapeResolution = static_cast<int>(ofRandom(8, 64));
        shapeCount = static_cast<int>(ofRandom(3, 12));
        backgroundColor = ofColor(ofRandom(50), ofRandom(50), ofRandom(50));
        mainColor = ofColor(ofRandom(255), ofRandom(255), ofRandom(255));
        accentColor = ofColor(ofRandom(255), ofRandom(255), ofRandom(255));
    } else if (key == kVK_ANSI_Equal) {
        // +: increase rotation speed
        rotationSpeed = ofClamp(rotationSpeed + 0.2f, 0.0f, 5.0f);
    } else if (key == kVK_ANSI_Minus) {
        // -: decrease rotation speed
        rotationSpeed = ofClamp(rotationSpeed - 0.2f, 0.0f, 5.0f);
    }
}

void GuiGroupsApp::keyReleased(int key) {
    (void)key;
}

void GuiGroupsApp::mouseMoved(int x, int y) {
    (void)x; (void)y;
}

void GuiGroupsApp::mouseDragged(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void GuiGroupsApp::mousePressed(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void GuiGroupsApp::mouseReleased(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void GuiGroupsApp::mouseScrolled(int x, int y, float scrollX, float scrollY) {
    (void)x; (void)y; (void)scrollX; (void)scrollY;
}

void GuiGroupsApp::windowResized(int w, int h) {
    // Recenter on window resize
    centerX = w / 2.0f;
    centerY = h / 2.0f;
}

extern "C" ofBaseApp* ofCreateApp() {
    return new GuiGroupsApp();
}
