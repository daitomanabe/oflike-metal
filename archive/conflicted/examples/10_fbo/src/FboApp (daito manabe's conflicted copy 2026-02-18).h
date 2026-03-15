#pragma once

// 10_fbo - ofFbo Demonstration
//
// Demonstrates ofFbo (Framebuffer Object) API with:
// - Offscreen rendering to FBO
// - Multiple render passes
// - Texture readback (ofFbo::readToPixels)
// - Multisampling / MSAA
// - Depth buffer usage
// - Multiple color attachments
// - FBO as texture source
//
// Controls:
// - 1-6: Switch FBO modes
// - SPACE: Toggle animation
// - M: Toggle MSAA (multisampling)
// - S: Save FBO contents to image
// - UP/DOWN: Adjust FBO resolution

#include <oflike/ofApp.h>
#include <oflike/graphics/ofGraphics.h>
#include <oflike/graphics/ofFbo.h>
#include <oflike/graphics/ofTrueTypeFont.h>
#include <oflike/3d/ofCamera.h>
#include <oflike/lighting/ofLight.h>
#include <oflike/lighting/ofMaterial.h>

class FboApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void windowResized(int w, int h) override;

private:
    void createFbos();
    void renderToFbo1();
    void renderToFbo2();
    void renderToMultiSampleFbo();
    void renderToMultiAttachmentFbo();
    void renderToDepthFbo();
    void drawFboContents();
    void drawUI();

    // FBOs for different use cases
    oflike::ofFbo fbo1_;                    // Basic offscreen rendering
    oflike::ofFbo fbo2_;                    // Second pass rendering
    oflike::ofFbo multiSampleFbo_;          // MSAA FBO
    oflike::ofFbo multiAttachmentFbo_;      // Multiple color attachments
    oflike::ofFbo depthFbo_;                // With depth buffer

    // Scene elements
    oflike::ofCamera camera_;
    oflike::ofLight light_;
    oflike::ofMaterial material_;

    // State
    int currentMode_ = 1;           // 1-6: Different FBO modes
    bool animating_ = true;
    bool useMsaa_ = true;
    int fboResolution_ = 512;
    float time_ = 0.0f;
    float rotation_ = 0.0f;

    // Debug timing
    double updateTime_ = 0.0;
    double renderFboTime_ = 0.0;
    double drawFboTime_ = 0.0;
    double drawUiTime_ = 0.0;
    double totalFrameTime_ = 0.0;
    double lastFrameTime_ = 0.0;
    int frameCount_ = 0;
    double avgFps_ = 0.0;
    bool showDebug_ = true;

    // Font for UI
    ofTrueTypeFont font_;
};
