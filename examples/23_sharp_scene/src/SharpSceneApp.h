#pragma once

/// Example 23: Sharp Scene
/// Demonstrates Sharp::SharpScene - Multi-object Gaussian Splatting scene management

#include <oflike/ofApp.h>
#include <oflike/3d/ofEasyCam.h>
#include <oflike/addons/apple_native/ofxSharp/SharpScene.h>
#include <oflike/addons/apple_native/ofxSharp/SharpGaussianCloud.h>
#include <oflike/addons/apple_native/ofxSharp/SharpGaussian.h>
#include <string>

class SharpSceneApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;

private:
    void drawAxes();
    void drawSceneBounds();
    void drawUI();
    void drawObjectInfo(Sharp::ObjectID id, const std::string& name, int index, int x, int& y, int lineHeight);
    void createScene();
    Sharp::GaussianCloud createProceduralCloud(int count, const oflike::ofColor& baseColor);
    void updateAnimations();
    void clearScene();
    void saveScene();
    void loadScene();

    // Sharp components
    Sharp::SharpScene scene;
    oflike::ofEasyCam camera;

    // Scene object IDs
    Sharp::ObjectID centerObj = Sharp::kInvalidObjectID;
    Sharp::ObjectID leftObj = Sharp::kInvalidObjectID;
    Sharp::ObjectID rightObj = Sharp::kInvalidObjectID;
    Sharp::ObjectID topObj = Sharp::kInvalidObjectID;

    // Animation
    float animationTime = 0.0f;
    bool animate = true;

    // UI state
    std::string statusMessage = "Press SPACE to create scene";
    bool sceneReady = false;
    int selectedObject = -1; // -1 = none, 0-3 = object index
};
