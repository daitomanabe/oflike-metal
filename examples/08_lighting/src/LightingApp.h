#pragma once

// 08_lighting - oflike-metal Example
//
// Demonstrates comprehensive lighting system:
// - ofLight: point, directional, spotlight
// - ofMaterial: ambient, diffuse, specular, shininess
// - Multiple lights (up to 8)
// - Phong shading
// - Interactive controls
//
// Controls:
//   1-3:     Toggle lights (point, directional, spot)
//   Q/W:     Adjust light 1 intensity
//   A/S:     Adjust light 2 intensity
//   Z/X:     Adjust light 3 intensity
//   4-6:     Switch material preset
//   UP/DOWN: Adjust shininess
//   SPACE:   Toggle animation
//   L:       Toggle lighting system
//   R:       Reset to defaults

#include <oflike/ofApp.h>
#include <oflike/3d/ofCamera.h>
#include <oflike/lighting/ofLight.h>
#include <oflike/lighting/ofMaterial.h>
#include <oflike/types/ofColor.h>

class LightingApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void windowResized(int w, int h) override;

private:
    void setupLights();
    void setupMaterials();
    void updateLightColors();
    void drawScene();
    void drawLightIndicators();
    void drawUI();
    oflike::ofMaterial& getCurrentMaterial();

    // Camera
    oflike::ofCamera camera;

    // Lights
    oflike::ofLight light1;  // Point light (orbiting)
    oflike::ofLight light2;  // Directional light (top-down)
    oflike::ofLight light3;  // Spotlight (front)

    bool light1Enabled;
    bool light2Enabled;
    bool light3Enabled;

    float light1Intensity;
    float light2Intensity;
    float light3Intensity;

    // Materials
    oflike::ofMaterial materialMetal;
    oflike::ofMaterial materialPlastic;
    oflike::ofMaterial materialPaint;

    int currentMaterial;  // 0=metal, 1=plastic, 2=paint
    float currentShininess;

    // Animation
    float animationTime;
    bool animationEnabled;
    bool lightingEnabled;
};
