#pragma once

/// Example 26: Image Classification with Core ML and Neural Engine
/// Demonstrates machine learning inference using ofxNeuralEngine

#include <oflike/ofApp.h>
#include <oflike/image/ofPixels.h>
#include <oflike/image/ofImage.h>
#include <oflike/addons/apple_native/ofxNeuralEngine/ofxNeuralEngine.h>
#include <string>
#include <vector>

class NeuralClassifyApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;

private:
    void createTestImage();
    void loadModelAndClassify();
    void runClassification();

    oflike::NeuralEngine::ImageClassifier classifier;
    oflike::ofPixels testPixels;
    oflike::ofImage testImage;
    std::vector<oflike::NeuralEngine::ClassificationResult> results;

    bool modelLoaded = false;
    bool imageReady = false;
    bool resultsReady = false;
    float classificationTime = 0.0f;

    // Test image parameters
    int imageWidth = 224;
    int imageHeight = 224;

    // UI state
    std::string statusMessage = "Press SPACE to load model and classify";
    int topK = 5;  // Number of top results to display
};
