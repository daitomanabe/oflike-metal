/// Example 06: 3D Primitives
/// Demonstrates 3D primitive rendering with lighting

#pragma once

#include <oflike/ofApp.h>
#include <oflike/graphics/ofGraphics.h>
#include <oflike/3d/ofCamera.h>
#include <oflike/lighting/ofLight.h>
#include <oflike/lighting/ofMaterial.h>
#include <oflike/types/ofColor.h>
#include <oflike/utils/ofUtils.h>
#include <string>

using namespace oflike;

class Primitives3DApp : public ofBaseApp {
public:
    ofCamera camera;
    float cameraDistance = 500.0f;
    float cameraRotationY = 0.0f;
    float cameraRotationX = 20.0f;

    bool rotating = true;
    float rotationAngle = 0.0f;

    bool lightingEnabled = true;
    ofLight light;

    ofMaterial redMaterial;
    ofMaterial greenMaterial;
    ofMaterial blueMaterial;
    ofMaterial yellowMaterial;
    ofMaterial cyanMaterial;
    ofMaterial magentaMaterial;

    bool wireframeMode = false;

    bool isDragging = false;
    float lastMouseX = 0.0f;
    float lastMouseY = 0.0f;

    // Debug info
    std::string lastKeyInfo = "None";

    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void mouseDragged(int x, int y, int button) override;
    void mousePressed(int x, int y, int button) override;
    void mouseReleased(int x, int y, int button) override;
    void mouseScrolled(int x, int y, float scrollX, float scrollY) override;
    void windowResized(int w, int h) override;

private:
    void drawAxes();
    void drawDebugInfo();
};
