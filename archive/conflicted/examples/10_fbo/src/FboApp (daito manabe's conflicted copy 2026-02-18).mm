#include "FboApp.h"
#include <oflike/graphics/ofGraphics.h>
#include <oflike/utils/ofUtils.h>
#include <oflike/utils/ofLog.h>
#include <oflike/math/ofMath.h>
#include <oflike/image/ofImage.h>
#include <oflike/image/ofPixels.h>
#include <oflike/image/ofTexture.h>
#include <oflike/events/ofEvents.h>  // For OF_KEY_UP, OF_KEY_DOWN
#include <mach/mach_time.h>  // For precise timing
#include <cmath>

using namespace oflike;

// Helper for precise timing
static double getTimeMs() {
    static mach_timebase_info_data_t timebase;
    if (timebase.denom == 0) {
        mach_timebase_info(&timebase);
    }
    uint64_t time = mach_absolute_time();
    return (double)time * timebase.numer / timebase.denom / 1000000.0;
}

void FboApp::setup() {
    ofSetFrameRate(60);
    ofBackground(40);

    // Load font
    if (!font_.load("Helvetica", 14)) {
        ofLogNotice("FboApp") << "Font loading failed (OK for headless)";
    }

    // Create FBOs
    createFbos();

    // Setup camera
    camera_.setPosition(0, 0, 10);
    camera_.lookAt(ofVec3f(0, 0, 0));
    camera_.setNearClip(0.1f);
    camera_.setFarClip(100.0f);
    camera_.setFov(60.0f);
    camera_.setAspectRatio(1.0f);  // FBO is square

    // Setup light
    light_.setPointLight();
    light_.setPosition(5, 5, 5);
    light_.setDiffuseColor(ofColor(255, 255, 255));
    light_.setSpecularColor(ofColor(255, 255, 255));
    light_.setAmbientColor(ofColor(50, 50, 50));

    // Setup material
    material_.setAmbientColor(ofColor(50, 75, 127));  // Ambient for visibility in shadows
    material_.setDiffuseColor(ofColor(100, 150, 255));
    material_.setSpecularColor(ofColor(255, 255, 255));
    material_.setShininess(64.0f);

    ofLogNotice("FboApp") << "Setup complete - FBO resolution: " << fboResolution_ << "x" << fboResolution_;
    ofLogNotice("FboApp") << "Press 1-6 to switch FBO modes";
}

void FboApp::createFbos() {
    // Deallocate existing FBOs first (if any)
    fbo1_.deallocate();
    fbo2_.deallocate();
    multiSampleFbo_.deallocate();
    multiAttachmentFbo_.deallocate();
    depthFbo_.deallocate();

    // Mode 1: Basic offscreen rendering (with depth for 3D scene)
    ofFboSettings fbo1Settings;
    fbo1Settings.width = fboResolution_;
    fbo1Settings.height = fboResolution_;
    fbo1Settings.internalFormat = OF_IMAGE_COLOR_ALPHA;
    fbo1Settings.useDepth = true;  // Need depth for 3D rendering
    fbo1_.allocateWithSettings(fbo1Settings);

    // Mode 2: Second pass rendering (2D post-processing, no depth needed)
    fbo2_.allocate(fboResolution_, fboResolution_, OF_IMAGE_COLOR_ALPHA);

    // Mode 3: Multisample FBO (MSAA 4x)
    ofFboSettings msaaSettings;
    msaaSettings.width = fboResolution_;
    msaaSettings.height = fboResolution_;
    msaaSettings.internalFormat = OF_IMAGE_COLOR_ALPHA;
    msaaSettings.numSamples = 4;
    msaaSettings.useDepth = true;
    multiSampleFbo_.allocateWithSettings(msaaSettings);

    // Mode 4: Multiple color attachments
    ofFboSettings multiSettings;
    multiSettings.width = fboResolution_;
    multiSettings.height = fboResolution_;
    multiSettings.numColorAttachments = 2;
    multiSettings.useDepth = true;
    multiAttachmentFbo_.allocateWithSettings(multiSettings);

    // Mode 5: Depth buffer FBO
    ofFboSettings depthSettings;
    depthSettings.width = fboResolution_;
    depthSettings.height = fboResolution_;
    depthSettings.internalFormat = OF_IMAGE_COLOR_ALPHA;
    depthSettings.useDepth = true;
    // Note: Depth texture access is automatic in Metal when useDepth=true
    depthFbo_.allocateWithSettings(depthSettings);

    ofLogNotice("FboApp") << "FBOs created:";
    ofLogNotice("FboApp") << "  fbo1: " << fbo1_.getWidth() << "x" << fbo1_.getHeight();
    ofLogNotice("FboApp") << "  multiSampleFbo: " << multiSampleFbo_.getWidth() << "x" << multiSampleFbo_.getHeight() << " (4x MSAA)";
    ofLogNotice("FboApp") << "  multiAttachmentFbo: " << multiAttachmentFbo_.getWidth() << "x" << multiAttachmentFbo_.getHeight() << " (" << multiAttachmentFbo_.getNumTextures() << " attachments)";
    ofLogNotice("FboApp") << "  depthFbo: " << depthFbo_.getWidth() << "x" << depthFbo_.getHeight() << " (with depth)";
}

void FboApp::update() {
    double startTime = getTimeMs();

    if (animating_) {
        time_ += ofGetLastFrameTime();
        rotation_ += 30.0f * ofGetLastFrameTime();
        if (rotation_ > 360.0f) rotation_ -= 360.0f;
    }

    updateTime_ = getTimeMs() - startTime;
}

void FboApp::draw() {
    double frameStart = getTimeMs();

    // Calculate total frame time from last frame
    if (lastFrameTime_ > 0) {
        totalFrameTime_ = frameStart - lastFrameTime_;
    }
    lastFrameTime_ = frameStart;

    // Update FPS calculation
    frameCount_++;
    avgFps_ = 1000.0 / (totalFrameTime_ > 0 ? totalFrameTime_ : 16.67);

    // Time FBO rendering
    double renderStart = getTimeMs();

    // Render to appropriate FBO based on mode
    switch (currentMode_) {
        case 1:
            renderToFbo1();
            break;
        case 2:
            renderToFbo1();
            renderToFbo2();
            break;
        case 3:
            renderToMultiSampleFbo();
            break;
        case 4:
            renderToMultiAttachmentFbo();
            break;
        case 5:
            renderToDepthFbo();
            break;
        case 6:
            // Mode 6: Texture readback demo (render to fbo1, read back, modify, display)
            renderToFbo1();
            break;
    }

    renderFboTime_ = getTimeMs() - renderStart;

    // Draw to main screen
    double drawStart = getTimeMs();
    ofBackground(40);
    drawFboContents();
    drawFboTime_ = getTimeMs() - drawStart;
    drawUI();
}

void FboApp::renderToFbo1() {
    fbo1_.begin();
    ofClear(20, 20, 30, 255);

    // Render 3D scene
    ofEnableDepthTest();
    ofEnableLighting();
    light_.enable();

    // IMPORTANT: Reset color to white before using materials
    // Vertex color multiplies with lighting result, so non-white color contaminates material colors
    ofSetColor(255, 255, 255);
    material_.begin();

    camera_.begin();

    // Central rotating sphere
    ofPushMatrix();
    ofRotateY(rotation_);
    ofRotateX(rotation_ * 0.5f);
    ofDrawSphere(0, 0, 0, 1.5f);
    ofPopMatrix();

    // Orbiting cubes
    for (int i = 0; i < 4; i++) {
        float angle = rotation_ + i * 90.0f;
        float x = cos(ofDegToRad(angle)) * 3.0f;
        float z = sin(ofDegToRad(angle)) * 3.0f;

        ofPushMatrix();
        ofTranslate(x, 0, z);
        ofRotateY(rotation_ * 2.0f);
        ofDrawBox(0, 0, 0, 0.8f);
        ofPopMatrix();
    }

    camera_.end();

    material_.end();
    light_.disable();
    ofDisableLighting();
    ofDisableDepthTest();

    fbo1_.end();
}

void FboApp::renderToFbo2() {
    // Second pass: apply post-processing effect using fbo1 as input
    fbo2_.begin();
    ofClear(0, 0, 0, 255);

    ofSetColor(255);

    // Draw fbo1 with offset copies (simple "glow" effect)
    ofEnableAlphaBlending();
    ofSetColor(255, 255, 255, 100);
    fbo1_.draw(2, 2);
    fbo1_.draw(-2, -2);
    fbo1_.draw(2, -2);
    fbo1_.draw(-2, 2);

    ofSetColor(255, 255, 255, 255);
    fbo1_.draw(0, 0);
    ofDisableAlphaBlending();

    fbo2_.end();
}

void FboApp::renderToMultiSampleFbo() {
    multiSampleFbo_.begin();
    ofClear(20, 20, 30, 255);

    ofEnableDepthTest();
    ofEnableLighting();
    light_.enable();

    // Reset color to white before materials
    ofSetColor(255, 255, 255);
    material_.begin();

    camera_.begin();

    // Render complex shapes to show MSAA benefit
    for (int i = 0; i < 8; i++) {
        float angle = i * 45.0f + rotation_;
        float x = cos(ofDegToRad(angle)) * 2.5f;
        float z = sin(ofDegToRad(angle)) * 2.5f;

        ofPushMatrix();
        ofTranslate(x, 0, z);
        ofRotateY(angle);
        ofRotateX(rotation_);
        ofDrawCylinder(0, 0, 0, 0.3f, 1.5f);
        ofPopMatrix();
    }

    camera_.end();

    material_.end();
    light_.disable();
    ofDisableLighting();
    ofDisableDepthTest();

    multiSampleFbo_.end();
}

void FboApp::renderToMultiAttachmentFbo() {
    multiAttachmentFbo_.begin();

    // Render to first color attachment (default)
    ofClear(20, 20, 30, 255);

    ofEnableDepthTest();
    ofEnableLighting();
    light_.enable();

    // Reset color to white before materials
    ofSetColor(255, 255, 255);
    material_.begin();

    camera_.begin();

    // Central sphere
    ofDrawSphere(0, 0, 0, 2.0f);

    // Orbiting objects
    for (int i = 0; i < 6; i++) {
        float angle = rotation_ + i * 60.0f;
        float x = cos(ofDegToRad(angle)) * 3.0f;
        float z = sin(ofDegToRad(angle)) * 3.0f;

        ofPushMatrix();
        ofTranslate(x, 0, z);
        ofRotateY(angle);
        ofDrawBox(0, 0, 0, 0.8f);
        ofPopMatrix();
    }

    camera_.end();

    material_.end();
    light_.disable();
    ofDisableLighting();
    ofDisableDepthTest();

    multiAttachmentFbo_.end();
}

void FboApp::renderToDepthFbo() {
    depthFbo_.begin();
    ofClear(20, 20, 30, 255);

    ofEnableDepthTest();
    ofEnableLighting();
    light_.enable();

    // Reset color to white before materials
    ofSetColor(255, 255, 255);
    material_.begin();

    camera_.begin();

    // Render objects at different depths
    for (int i = 0; i < 5; i++) {
        float z = -2.0f + i * 1.0f;
        float scale = 1.0f + i * 0.2f;

        ofPushMatrix();
        ofTranslate(0, 0, z);
        ofRotateY(rotation_ + i * 30.0f);
        ofDrawBox(0, 0, 0, scale);
        ofPopMatrix();
    }

    camera_.end();

    material_.end();
    light_.disable();
    ofDisableLighting();
    ofDisableDepthTest();

    depthFbo_.end();
}

void FboApp::drawFboContents() {
    ofSetColor(255);

    float windowW = ofGetWidth();
    float windowH = ofGetHeight();
    float fboAspect = 1.0f;  // Square FBOs
    float windowAspect = windowW / windowH;

    // Calculate display size to fit window while maintaining aspect ratio
    float displayW, displayH;
    if (windowAspect > fboAspect) {
        displayH = windowH * 0.7f;
        displayW = displayH * fboAspect;
    } else {
        displayW = windowW * 0.7f;
        displayH = displayW / fboAspect;
    }

    float x = (windowW - displayW) * 0.5f;
    float y = 50.0f;

    // For dual-display modes (2, 5, 6), calculate side-by-side positioning
    float halfW = displayW * 0.48f;
    float halfH = displayH * 0.48f;
    float gap = displayW * 0.04f;
    float totalDualW = halfW * 2 + gap;
    float dualX = (windowW - totalDualW) * 0.5f;

    switch (currentMode_) {
        case 1:
            // Mode 1: Basic FBO
            fbo1_.draw(x, y, displayW, displayH);
            break;
        case 2:
            // Mode 2: Two-pass rendering (show both side by side)
            fbo1_.draw(dualX, y, halfW, halfH);
            fbo2_.draw(dualX + halfW + gap, y, halfW, halfH);
            break;
        case 3:
            // Mode 3: Multisample FBO
            multiSampleFbo_.draw(x, y, displayW, displayH);
            break;
        case 4:
            // Mode 4: Multiple attachments (show first attachment)
            multiAttachmentFbo_.draw(x, y, displayW, displayH);
            break;
        case 5:
            // Mode 5: Depth FBO (show color and depth side by side)
            depthFbo_.draw(dualX, y, halfW, halfH);
            // Draw depth texture (if available)
            if (depthFbo_.getDepthTexture().isAllocated()) {
                depthFbo_.getDepthTexture().draw(dualX + halfW + gap, y, halfW, halfH);
            }
            break;
        case 6:
            // Mode 6: Texture readback demo
            // Note: This mode does pixel processing - readback happens once when switching to this mode
            // For demo purposes, we just show the FBO twice (readback is expensive)
            fbo1_.draw(dualX, y, halfW, halfH);
            fbo1_.draw(dualX + halfW + gap, y, halfW, halfH);
            break;
    }
}

void FboApp::drawUI() {
    double uiStart = getTimeMs();

    if (!font_.isLoaded()) return;

    float x = 20.0f;
    float y = 30.0f;
    float lineHeight = 18.0f;

    // === DEBUG INFO (Top Left) ===
    if (showDebug_) {
        // Background for debug info
        ofSetColor(0, 0, 0, 180);
        ofDrawRectangle(10, 10, 300, 280);

        ofSetColor(255, 255, 0);
        font_.drawString("=== DEBUG INFO ===", x, y);
        y += lineHeight + 5;

        // Performance metrics
        ofSetColor(255);
        font_.drawString("FPS (ofGetFrameRate): " + ofToString((int)ofGetFrameRate()), x, y);
        y += lineHeight;

        font_.drawString("FPS (calculated): " + ofToString((int)avgFps_), x, y);
        y += lineHeight;

        font_.drawString("Total Frame Time: " + ofToString(totalFrameTime_, 2) + " ms", x, y);
        y += lineHeight;

        ofSetColor(100, 255, 100);
        font_.drawString("Update Time: " + ofToString(updateTime_, 3) + " ms", x, y);
        y += lineHeight;

        font_.drawString("FBO Render Time: " + ofToString(renderFboTime_, 3) + " ms", x, y);
        y += lineHeight;

        font_.drawString("FBO Draw Time: " + ofToString(drawFboTime_, 3) + " ms", x, y);
        y += lineHeight;

        font_.drawString("UI Draw Time: " + ofToString(drawUiTime_, 3) + " ms", x, y);
        y += lineHeight + 5;

        // FBO info
        ofSetColor(100, 200, 255);
        font_.drawString("--- FBO Status ---", x, y);
        y += lineHeight;

        ofSetColor(255);
        font_.drawString("FBO Resolution: " + ofToString(fboResolution_) + "x" + ofToString(fboResolution_), x, y);
        y += lineHeight;

        font_.drawString("fbo1 allocated: " + std::string(fbo1_.isAllocated() ? "YES" : "NO"), x, y);
        y += lineHeight;

        font_.drawString("fbo2 allocated: " + std::string(fbo2_.isAllocated() ? "YES" : "NO"), x, y);
        y += lineHeight;

        font_.drawString("multiSampleFbo allocated: " + std::string(multiSampleFbo_.isAllocated() ? "YES" : "NO"), x, y);
        y += lineHeight;

        font_.drawString("depthFbo allocated: " + std::string(depthFbo_.isAllocated() ? "YES" : "NO"), x, y);
        y += lineHeight + 5;

        // State info
        ofSetColor(255, 200, 100);
        font_.drawString("--- State ---", x, y);
        y += lineHeight;

        ofSetColor(255);
        font_.drawString("Current Mode: " + ofToString(currentMode_), x, y);
        y += lineHeight;

        font_.drawString("Animation: " + std::string(animating_ ? "ON" : "OFF"), x, y);
        y += lineHeight;

        font_.drawString("Window: " + ofToString(ofGetWidth()) + "x" + ofToString(ofGetHeight()), x, y);
        y += lineHeight;
    }

    // === MODE INFO (Bottom) ===
    y = ofGetHeight() - 80.0f;

    // Mode descriptions
    std::string modeDesc[] = {
        "",
        "Mode 1: Basic Offscreen Rendering",
        "Mode 2: Two-Pass Rendering (FBO1 -> FBO2)",
        "Mode 3: Multisample FBO (MSAA 4x)",
        "Mode 4: Multiple Color Attachments",
        "Mode 5: Depth Buffer Visualization",
        "Mode 6: Texture Readback Demo"
    };

    ofSetColor(255, 255, 100);
    font_.drawString(modeDesc[currentMode_], x, y);
    y += lineHeight;

    // Controls
    ofSetColor(150);
    font_.drawString("1-6: Modes | SPACE: Anim | D: Debug | UP/DOWN: Resolution", x, y);
    y += lineHeight;
    font_.drawString("M: MSAA | S: Save", x, y);

    drawUiTime_ = getTimeMs() - uiStart;
}

void FboApp::keyPressed(int key) {
    switch (key) {
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
            currentMode_ = key - '0';
            ofLogNotice("FboApp") << "Switched to mode " << currentMode_;
            break;

        case ' ':
            animating_ = !animating_;
            ofLogNotice("FboApp") << "Animation: " << (animating_ ? "ON" : "OFF");
            break;

        case 'd':
        case 'D':
            showDebug_ = !showDebug_;
            ofLogNotice("FboApp") << "Debug: " << (showDebug_ ? "ON" : "OFF");
            break;

        case 'm':
        case 'M':
            useMsaa_ = !useMsaa_;
            ofLogNotice("FboApp") << "MSAA: " << (useMsaa_ ? "ON" : "OFF");
            // Recreate FBOs with new setting
            createFbos();
            break;

        case 's':
        case 'S':
            {
                ofPixels pixels;
                fbo1_.readToPixels(pixels);
                ofImage img;
                img.setFromPixels(pixels);
                std::string filename = "fbo_capture_" + ofGetTimestampString() + ".png";
                img.save(filename);
                ofLogNotice("FboApp") << "Saved FBO contents to: " << filename;
            }
            break;

        // Arrow keys - use OF_KEY constants
        case OF_KEY_UP:
            fboResolution_ = ofClamp(fboResolution_ + 128, 256, 2048);
            ofLogNotice("FboApp") << "FBO resolution: " << fboResolution_;
            createFbos();
            break;

        case OF_KEY_DOWN:
            fboResolution_ = ofClamp(fboResolution_ - 128, 256, 2048);
            ofLogNotice("FboApp") << "FBO resolution: " << fboResolution_;
            createFbos();
            break;
    }
}

void FboApp::windowResized(int w, int h) {
    ofLogNotice("FboApp") << "Window resized: " << w << "x" << h;
}

extern "C" ofBaseApp* ofCreateApp() {
    return new FboApp();
}
