#pragma once

/// Example 21: Face Detection with Vision.framework
/// Demonstrates computer vision using ofxOpenCv (Vision.framework)

#include <oflike/ofApp.h>
#include <oflike/image/ofPixels.h>
#include <oflike/addons/ofxOpenCv/ofxOpenCv.h>
#include <string>
#include <vector>

class FaceDetectionApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;

private:
    void createTestPixels();
    void runDetection();

    oflike::ofPixels testPixels;
    oflike::ofxCv::VisionDetector detector;
    std::vector<oflike::ofxCv::FaceDetection> faces;
    bool pixelsReady = false;
    bool detectionsReady = false;
    float detectionTime = 0.0f;
    int imageWidth = 640;
    int imageHeight = 480;
};
