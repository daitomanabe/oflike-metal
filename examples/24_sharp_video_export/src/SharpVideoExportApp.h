#pragma once

/// Example 24: Sharp Video Export
/// Demonstrates Sharp::VideoExporter - Export Gaussian Splatting animations to video

#include <oflike/ofApp.h>
#include <oflike/3d/ofEasyCam.h>
#include <oflike/addons/apple_native/ofxSharp/SharpVideoExporter.h>
#include <oflike/addons/apple_native/ofxSharp/SharpCameraPath.h>
#include <oflike/addons/apple_native/ofxSharp/SharpScene.h>
#include <oflike/addons/apple_native/ofxSharp/SharpGaussianCloud.h>
#include <oflike/addons/apple_native/ofxSharp/SharpGaussian.h>
#include <string>

class SharpVideoExportApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;

private:
    void drawAxes();
    void drawSceneBounds();
    void drawUI();
    void updateExportSettings();
    void createScene();
    Sharp::GaussianCloud createProceduralCloud(int count, const oflike::ofColor& baseColor);
    void startExport();
    void cancelExport();
    void clearScene();

    // Sharp components
    Sharp::SharpScene scene;
    Sharp::CameraPath cameraPath;
    Sharp::VideoExporter exporter;
    oflike::ofEasyCam camera;

    // Scene objects
    Sharp::ObjectID centerObj = Sharp::kInvalidObjectID;
    Sharp::ObjectID orbitObj = Sharp::kInvalidObjectID;

    // Export state
    bool isExporting = false;
    bool sceneReady = false;
    float exportProgress = 0.0f;
    size_t exportedFrames = 0;
    size_t totalFrames = 0;
    std::string exportStatus = "Ready";
    std::string lastExportPath;

    // Export settings
    Sharp::VideoExportSettings settings;
    int selectedCodec = 1; // 0=H264, 1=H265, 2=ProRes422, 3=ProRes4444
    int selectedResolution = 1; // 0=720p, 1=1080p, 2=1440p, 3=4K
    int selectedQuality = 2; // 0=Low, 1=Medium, 2=High, 3=Lossless
    int exportFramerate = 30;
    float exportDuration = 5.0f; // seconds

    // UI state
    std::string statusMessage = "Press SPACE to create scene, then E to export";
};
