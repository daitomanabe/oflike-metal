#include "ShapesApp.h"
#include <cmath>

void ShapesApp::setup() {
    ofSetFrameRate(60);
}

void ShapesApp::update() {
    hue += 0.5f;
    if (hue > 255.0f) hue = 0.0f;

    rotation += 0.5f;
    if (rotation > 360.0f) rotation -= 360.0f;
}

void ShapesApp::draw() {
    ofBackground(30);

    float gridX = ofGetWidth() / 6.0f;
    float gridY = ofGetHeight() / 4.0f;

    if (fillEnabled) {
        ofFill();
    } else {
        ofNoFill();
    }
    ofSetLineWidth(lineWidth);

    // Row 1: Basic shapes
    ofColor c1 = ofColor::fromHsb(hue, 200, 255);
    ofSetColor(c1.r, c1.g, c1.b);
    ofDrawCircle(gridX * 1, gridY * 1, 60);

    ofColor c2 = ofColor::fromHsb(fmod(hue + 40, 255), 200, 255);
    ofSetColor(c2.r, c2.g, c2.b);
    ofDrawRectangle(gridX * 2 - 60, gridY * 1 - 40, 120, 80);

    ofColor c3 = ofColor::fromHsb(fmod(hue + 80, 255), 200, 255);
    ofSetColor(c3.r, c3.g, c3.b);
    ofDrawTriangle(
        gridX * 3, gridY * 1 - 60,
        gridX * 3 - 50, gridY * 1 + 40,
        gridX * 3 + 50, gridY * 1 + 40
    );

    ofColor c4 = ofColor::fromHsb(fmod(hue + 120, 255), 200, 255);
    ofSetColor(c4.r, c4.g, c4.b);
    ofDrawEllipse(gridX * 4, gridY * 1, 80, 50);

    ofColor c5 = ofColor::fromHsb(fmod(hue + 160, 255), 200, 255);
    ofSetColor(c5.r, c5.g, c5.b);
    ofDrawRectRounded(gridX * 5 - 60, gridY * 1 - 40, 120, 80, 20);

    // Row 2: Lines
    ofColor c6 = ofColor::fromHsb(fmod(hue + 200, 255), 200, 255);
    ofSetColor(c6.r, c6.g, c6.b);
    ofDrawLine(gridX * 1 - 40, gridY * 2 - 30, gridX * 1 + 40, gridY * 2 + 30);
    ofDrawLine(gridX * 1 - 40, gridY * 2 + 30, gridX * 1 + 40, gridY * 2 - 30);

    // Rotating hexagon
    ofColor c7 = ofColor::fromHsb(fmod(hue + 240, 255), 200, 255);
    ofSetColor(c7.r, c7.g, c7.b);
    float px = gridX * 2;
    float py = gridY * 2;
    for (int i = 0; i < 6; i++) {
        float x1 = px + cos(rotation * 0.017453f + i * 1.047f) * 50;
        float y1 = py + sin(rotation * 0.017453f + i * 1.047f) * 50;
        float x2 = px + cos(rotation * 0.017453f + (i+1) * 1.047f) * 50;
        float y2 = py + sin(rotation * 0.017453f + (i+1) * 1.047f) * 50;
        ofDrawLine(x1, y1, x2, y2);
    }

    // Star using ofPath
    ofPath starPath;
    float cx = gridX * 3;
    float cy = gridY * 2;
    float outerRadius = 60;
    float innerRadius = 25;

    starPath.moveTo(cx + outerRadius, cy);
    for (int i = 0; i < 10; i++) {
        float angle = i * 36.0f * 0.017453f;
        float radius = (i % 2 == 0) ? outerRadius : innerRadius;
        float x = cx + cos(angle) * radius;
        float y = cy + sin(angle) * radius;
        starPath.lineTo(x, y);
    }
    starPath.close();

    if (fillEnabled) {
        starPath.setFilled(true);
        starPath.setStrokeWidth(0);
    } else {
        starPath.setFilled(false);
        starPath.setStrokeWidth(lineWidth);
    }
    ofColor c9 = ofColor::fromHsb(fmod(hue + 60, 255), 200, 255);
    starPath.setColor(c9.r, c9.g, c9.b);
    starPath.draw();

    // Hexagon using ofPath
    ofPath hexPath;
    cx = gridX * 5;
    cy = gridY * 2;
    float hexRadius = 60;

    for (int i = 0; i < 6; i++) {
        float angle = i * 60.0f * 0.017453f;
        float x = cx + cos(angle) * hexRadius;
        float y = cy + sin(angle) * hexRadius;
        if (i == 0) {
            hexPath.moveTo(x, y, 0);
        } else {
            hexPath.lineTo(x, y, 0);
        }
    }
    hexPath.close();

    if (fillEnabled) {
        hexPath.setFilled(true);
        hexPath.setStrokeWidth(0);
    } else {
        hexPath.setFilled(false);
        hexPath.setStrokeWidth(lineWidth);
    }
    ofColor c11 = ofColor::fromHsb(fmod(hue + 140, 255), 200, 255);
    hexPath.setColor(c11.r, c11.g, c11.b);
    hexPath.draw();

    // Arc using ofPath
    ofColor c14 = ofColor::fromHsb(fmod(hue + 220, 255), 200, 255);
    ofSetColor(c14.r, c14.g, c14.b);
    ofPath arcPath;
    arcPath.arc(gridX * 2, gridY * 3, 60, 45, 315);
    arcPath.setFilled(false);
    arcPath.setStrokeWidth(lineWidth);
    ofColor c15 = ofColor::fromHsb(fmod(hue + 220, 255), 200, 255);
    arcPath.setColor(c15.r, c15.g, c15.b);
    arcPath.draw();
}

void ShapesApp::keyPressed(int key) {
    if (key == ' ') {
        fillEnabled = !fillEnabled;
    } else if (key == '+' || key == '=') {
        lineWidth += 1.0f;
        if (lineWidth > 10.0f) lineWidth = 10.0f;
    } else if (key == '-' || key == '_') {
        lineWidth -= 1.0f;
        if (lineWidth < 1.0f) lineWidth = 1.0f;
    }
}

void ShapesApp::windowResized(int w, int h) {
    (void)w; (void)h;
}

extern "C" ofBaseApp* ofCreateApp() {
    return new ShapesApp();
}
