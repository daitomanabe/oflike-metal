/// Example 05: Typography and Font Rendering
/// Demonstrates ofTrueTypeFont capabilities

#pragma once

#include <oflike/ofApp.h>
#include <oflike/graphics/ofGraphics.h>
#include <oflike/graphics/ofTrueTypeFont.h>
#include <oflike/types/ofColor.h>
#include <oflike/utils/ofUtils.h>

using namespace oflike;

class TypographyApp : public ofBaseApp {
public:
    ofTrueTypeFont titleFont;
    ofTrueTypeFont bodyFont;
    ofTrueTypeFont monoFont;
    ofTrueTypeFont japaneseFont;

    float time = 0.0f;
    float waveOffset = 0.0f;

    // Debug info
    size_t lastVertexCount = 0;
    size_t lastDrawCalls = 0;

    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void windowResized(int w, int h) override;
};
