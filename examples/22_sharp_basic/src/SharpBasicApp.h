#pragma once

/// Example 22: Sharp Basic
/// Demonstrates ofxSharp - 3D Gaussian Splatting from a single image

#include <oflike/ofApp.h>
#include <oflike/3d/ofEasyCam.h>
#include <oflike/image/ofImage.h>
#include <oflike/addons/apple_native/ofxSharp/ofxSharp.h>
#include <string>

class SharpBasicApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;

private:
    void drawUI();
    void loadAndGenerate();
    void createTestImage();

    // Sharp components
    oflike::ofxSharp sharp;
    oflike::ofEasyCam camera;
    oflike::ofImage sourceImage;

    // UI state
    bool isGenerating = false;
    bool cloudReady = false;
    std::string statusMessage = "Press SPACE to load image and generate 3D";

    // Rendering settings
    float splatScale = 1.0f;
    float opacityScale = 1.0f;
    bool depthSort = true;
    bool antiAliasing = true;
    int shDegree = 3;

    // Info display
    double lastInferenceTime = 0.0;
    size_t gaussianCount = 0;
};
