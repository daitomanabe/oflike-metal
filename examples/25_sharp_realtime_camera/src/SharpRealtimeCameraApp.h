#pragma once

/// Example 25: Sharp Realtime Camera
/// Demonstrates ofxSharp with live camera input - Real-time 3D Gaussian Splatting

#include <oflike/ofApp.h>
#include <oflike/3d/ofEasyCam.h>
#include <oflike/image/ofImage.h>
#include <oflike/addons/apple_native/ofxSharp/ofxSharp.h>
#include <string>

// Forward declarations for Objective-C types
#ifdef __OBJC__
@class AVCaptureSession;
@class CameraCaptureDelegate;
#else
typedef void AVCaptureSession;
typedef void CameraCaptureDelegate;
#endif

class SharpRealtimeCameraApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void exit() override;

private:
    void drawUI();
    void startCamera();
    void stopCamera();
    void processCameraFrame(void* pixelBuffer);
    void generateFromCurrentFrame();

    // Sharp components
    oflike::ofxSharp sharp;
    oflike::ofEasyCam camera;

    // Camera capture
    AVCaptureSession* captureSession;
    CameraCaptureDelegate* captureDelegate;
    void* videoQueue; // dispatch_queue_t

    // Frame buffers
    oflike::ofImage currentFrame;
    oflike::ofImage displayFrame;
    bool hasNewFrame = false;
    bool displayCamera = true;

    // Generation state
    bool autoGenerate = false;
    bool isGenerating = false;
    bool cloudReady = false;
    float generationCooldown = 0.0f;
    float cooldownDuration = 2.0f; // Minimum seconds between generations

    // Stats
    double lastInferenceTime = 0.0;
    size_t gaussianCount = 0;
    int frameCount = 0;
    int capturedFrames = 0;
    float lastGenerationTime = 0.0f;

    // UI
    std::string statusMessage = "Press SPACE to start camera";
    bool cameraActive = false;

    // Settings
    float splatScale = 1.0f;
    float opacityScale = 1.0f;
    int shDegree = 3;
};
