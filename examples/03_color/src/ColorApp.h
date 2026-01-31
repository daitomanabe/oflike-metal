/// Example 03: Color Operations
/// Demonstrates comprehensive color manipulation capabilities

#pragma once

#include <oflike/ofApp.h>
#include <oflike/graphics/ofGraphics.h>
#include <oflike/types/ofColor.h>
#include <oflike/utils/ofUtils.h>

using namespace oflike;

class ColorApp : public ofBaseApp {
public:
    float hue = 0.0f;
    float time = 0.0f;
    float lerpAmount = 0.0f;
    bool lerpDirection = true;

    ofColor color1;
    ofColor color2;
    ofColor lerpedColor;

    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void windowResized(int w, int h) override;

private:
    void drawColorBox(float x, float y, float size, const ofColor& color, const char* label);
    void drawFPSIndicator(float x, float y, float fps);
};
