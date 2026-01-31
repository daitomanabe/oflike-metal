#pragma once

// Example 07: Camera - ofCamera and ofEasyCam demonstrations
//
// Demonstrates camera systems with oflike-metal:
// - ofCamera: Manual camera control with position, orientation, lookAt
// - ofEasyCam: Interactive camera with automatic mouse orbit/zoom
// - Camera switching (toggle between manual and EasyCam)
// - Multiple 3D objects for reference
// - Camera position display
// - Smooth transitions between cameras
//
// Controls:
// - TAB: Switch between manual camera and EasyCam
// - W/S: Move camera forward/backward (manual mode only)
// - A/D: Move camera left/right (manual mode only)
// - Q/E: Move camera up/down (manual mode only)
// - Arrow keys: Rotate camera (manual mode only)
// - Mouse drag: Orbit camera (EasyCam mode only)
// - Mouse wheel: Zoom in/out (EasyCam mode only)
// - SPACE: Toggle animation
// - R: Reset camera to default position

#include <oflike/ofApp.h>
#include <oflike/3d/ofCamera.h>
#include <oflike/3d/ofEasyCam.h>
#include <oflike/lighting/ofLight.h>
#include <oflike/lighting/ofMaterial.h>
#include <oflike/types/ofColor.h>

class CameraApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;

    void keyPressed(int key) override;
    void keyReleased(int key) override;
    void mouseMoved(int x, int y) override;
    void mouseDragged(int x, int y, int button) override;
    void mousePressed(int x, int y, int button) override;
    void mouseReleased(int x, int y, int button) override;
    void mouseScrolled(int x, int y, float scrollX, float scrollY) override;
    void windowResized(int w, int h) override;

private:
    void drawGrid();
    void drawAxes(const oflike::ofVec3f& position, float length);
    void drawScene();
    void drawUI();

    // Cameras
    oflike::ofCamera manualCamera;
    oflike::ofEasyCam easyCamera;
    bool useEasyCam = false;

    // Manual camera control state
    float cameraSpeed = 5.0f;
    float rotationSpeed = 2.0f;
    oflike::ofVec3f cameraVelocity;
    float cameraPitch = 0.0f;   // X rotation
    float cameraYaw = 0.0f;     // Y rotation

    // Animation
    bool animating = true;
    float animationTime = 0.0f;

    // Lighting
    oflike::ofLight light1;
    oflike::ofLight light2;
    oflike::ofMaterial material1;
    oflike::ofMaterial material2;
    oflike::ofMaterial material3;
};
