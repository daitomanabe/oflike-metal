#pragma once

// 12_easycam - ofEasyCam Focused Demonstration
//
// Demonstrates ofEasyCam features with:
// - Mouse orbit control (left drag to rotate)
// - Mouse zoom control (right drag or scroll wheel)
// - Target setting and manipulation
// - Distance control
// - Inertia toggle
// - Auto distance
// - Reset functionality
// - Interactive scene with multiple objects
// - Visual feedback for camera state
// - Mouse input enable/disable
//
// Controls:
// - Mouse Left Drag: Orbit around target
// - Mouse Right Drag: Zoom in/out
// - Mouse Wheel: Zoom in/out
// - 1-5: Set different preset targets
// - +/-: Adjust distance
// - I: Toggle inertia
// - M: Toggle mouse input
// - A: Toggle auto distance
// - R: Reset to default view
// - T: Animate target position
// - SPACE: Reset camera orientation

#include <oflike/ofApp.h>
#include <oflike/3d/ofEasyCam.h>
#include <oflike/lighting/ofLight.h>
#include <oflike/lighting/ofMaterial.h>
#include <oflike/graphics/ofTrueTypeFont.h>
#include <oflike/types/ofColor.h>

class EasyCamApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void mouseDragged(int x, int y, int button) override;
    void mousePressed(int x, int y, int button) override;
    void mouseReleased(int x, int y, int button) override;
    void mouseScrolled(int x, int y, float scrollX, float scrollY) override;

private:
    void drawScene();
    void drawGrid();
    void drawTarget();
    void drawCameraInfo();
    void drawControls();
    void setPresetTarget(int preset);

    // Camera
    oflike::ofEasyCam camera_;

    // Scene objects
    oflike::ofLight light1_;
    oflike::ofLight light2_;
    oflike::ofMaterial material_;

    // Target animation
    bool animateTarget_ = false;
    float animationTime_ = 0.0f;
    oflike::ofVec3f targetCenter_;

    // Preset targets
    oflike::ofVec3f presetTargets_[5];

    // Camera state tracking
    bool inertiaEnabled_ = true;
    bool mouseInputEnabled_ = true;
    bool autoDistance_ = false;

    // Font
    ofTrueTypeFont font_;

    // Colors
    oflike::ofColor targetColor_;
    oflike::ofColor gridColor_;
};
