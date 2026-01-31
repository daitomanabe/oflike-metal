/// Example 02: Shape Drawing
/// Demonstrates comprehensive shape drawing capabilities

#pragma once

#include <oflike/ofApp.h>
#include <oflike/graphics/ofGraphics.h>
#include <oflike/graphics/ofPath.h>
#include <oflike/types/ofColor.h>
#include <oflike/utils/ofUtils.h>

using namespace oflike;

class ShapesApp : public ofBaseApp {
public:
    bool fillEnabled = true;
    float lineWidth = 2.0f;
    float hue = 0.0f;
    float rotation = 0.0f;

    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void windowResized(int w, int h) override;
};
