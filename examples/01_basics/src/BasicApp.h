/// Example 01: Basic Drawing
/// Demonstrates basic oflike-metal drawing capabilities

#pragma once

#include <oflike/ofApp.h>
#include <oflike/graphics/ofGraphics.h>
#include <oflike/types/ofColor.h>
#include <oflike/utils/ofUtils.h>

class BasicApp : public ofBaseApp {
public:
    float circleX = 0.0f;
    float circleY = 0.0f;
    float angle = 0.0f;

    void setup() override;
    void update() override;
    void draw() override;
    void windowResized(int w, int h) override;
};
