/// Example 04: Image Loading and Manipulation
/// Demonstrates ofImage loading, drawing, pixel manipulation

#pragma once

#include <oflike/ofApp.h>
#include <oflike/graphics/ofGraphics.h>
#include <oflike/image/ofImage.h>
#include <oflike/graphics/ofTrueTypeFont.h>
#include <oflike/utils/ofUtils.h>

using namespace oflike;

class ImageApp : public ofBaseApp {
public:
    ofImage originalImage;
    ofImage tintedImage;
    ofImage grayscaleImage;
    ofImage croppedImage;
    ofImage resizedImage;

    int mode = 0;
    float time = 0.0f;
    ofTrueTypeFont debugFont;

    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void windowResized(int w, int h) override;

private:
    void createTestImage();
    void createTintedImage();
    void createGrayscaleImage();
    void createCroppedImage();
    void createResizedImage();
    void drawImageWithEffects(float x, float y);
};
