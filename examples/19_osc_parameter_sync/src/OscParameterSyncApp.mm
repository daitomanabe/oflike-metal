#include "OscParameterSyncApp.h"
#include <oflike/graphics/ofGraphics.h>
#include <oflike/utils/ofUtils.h>
#include <oflike/utils/ofLog.h>
#include <algorithm>

void OscParameterSyncApp::setup() {
    ofSetFrameRate(60);

    // Setup parameters
    volume.set("volume", 0.5f, 0.0f, 1.0f);
    frequency.set("frequency", 440, 100, 1000);
    enabled.set("enabled", true);

    // Create parameter group
    audioParams.setName("audio");
    audioParams.add(std::make_shared<ofParameter<float>>(volume));
    audioParams.add(std::make_shared<ofParameter<int>>(frequency));
    audioParams.add(std::make_shared<ofParameter<bool>>(enabled));

    // Setup OSC parameter sync
    // Sends to localhost:9001, receives on 9000
    oscSync.setup("localhost", 9001, 9000);

    // Add individual parameters
    oscSync.add(volume, "/audio/volume");
    oscSync.add(frequency, "/audio/frequency");
    oscSync.add(enabled, "/audio/enabled");

    oflike::ofLogNotice() << "OSC Parameter Sync started";
    oflike::ofLogNotice() << "Sending to: localhost:9001";
    oflike::ofLogNotice() << "Receiving on: 9000";
    oflike::ofLogNotice() << "";
    oflike::ofLogNotice() << "Use another OSC app to send/receive:";
    oflike::ofLogNotice() << "  /audio/volume [0.0-1.0]";
    oflike::ofLogNotice() << "  /audio/frequency [100-1000]";
    oflike::ofLogNotice() << "  /audio/enabled [true/false]";
}

void OscParameterSyncApp::update() {
    // Update OSC sync (processes incoming messages)
    oscSync.update();
}

void OscParameterSyncApp::draw() {
    ofBackground(30);

    int y = 50;
    int lineHeight = 40;
    int boxWidth = 400;

    // Title box
    ofSetColor(60);
    ofDrawRectangle(30, y - 20, boxWidth, 40);
    ofSetColor(255, 200, 0);
    ofDrawRectangle(30, y - 20, boxWidth, 30);

    y += 50;

    // Volume bar
    ofSetColor(60);
    ofDrawRectangle(30, y, boxWidth, 50);
    ofSetColor(100, 200, 100);
    ofDrawRectangle(150, y + 15, volume.get() * 250, 20);
    ofSetColor(255);
    ofDrawRectangle(30, y, boxWidth, 25);

    y += lineHeight + 20;

    // Frequency bar
    ofSetColor(60);
    ofDrawRectangle(30, y, boxWidth, 50);
    float freqNorm = (frequency.get() - 100.0f) / (1000.0f - 100.0f);
    ofSetColor(100, 100, 200);
    ofDrawRectangle(150, y + 15, freqNorm * 250, 20);
    ofSetColor(255);
    ofDrawRectangle(30, y, boxWidth, 25);

    y += lineHeight + 20;

    // Enabled indicator
    ofSetColor(60);
    ofDrawRectangle(30, y, boxWidth, 50);
    if (enabled.get()) {
        ofSetColor(0, 255, 0);
    } else {
        ofSetColor(255, 0, 0);
    }
    ofDrawRectangle(150, y + 15, 60, 20);
    ofSetColor(255);
    ofDrawRectangle(30, y, boxWidth, 25);

    y += lineHeight + 40;

    // OSC Addresses box
    ofSetColor(50);
    ofDrawRectangle(30, y, boxWidth, 120);
    ofSetColor(150, 150, 255);
    ofDrawRectangle(30, y, boxWidth, 25);

    y += 150;

    // Instructions box
    ofSetColor(50);
    ofDrawRectangle(30, y, boxWidth, 60);
    ofSetColor(200, 200, 200);
    ofDrawRectangle(30, y, boxWidth, 25);

    // Controls hint
    y += 80;
    ofSetColor(100);
    ofDrawRectangle(30, y, boxWidth, 80);
    ofSetColor(150);
    ofDrawRectangle(30, y, boxWidth, 25);
}

void OscParameterSyncApp::keyPressed(int key) {
    // macOS key codes
    enum {
        kVK_ANSI_Q = 12,
        kVK_ANSI_A = 0,
        kVK_ANSI_W = 13,
        kVK_ANSI_S = 1,
        kVK_ANSI_E = 14,
        kVK_Space = 49
    };

    // Volume control
    if (key == kVK_ANSI_Q) {
        volume.set(std::min(1.0f, volume.get() + 0.1f));
    }
    if (key == kVK_ANSI_A) {
        volume.set(std::max(0.0f, volume.get() - 0.1f));
    }

    // Frequency control
    if (key == kVK_ANSI_W) {
        frequency.set(std::min(1000, frequency.get() + 50));
    }
    if (key == kVK_ANSI_S) {
        frequency.set(std::max(100, frequency.get() - 50));
    }

    // Toggle enabled
    if (key == kVK_ANSI_E) {
        enabled.set(!enabled.get());
    }

    // Send all parameters
    if (key == kVK_Space) {
        oscSync.sendAll();
        oflike::ofLogNotice() << "Sent all parameters via OSC";
    }
}

void OscParameterSyncApp::keyReleased(int key) {
    (void)key;
}

void OscParameterSyncApp::mouseMoved(int x, int y) {
    (void)x; (void)y;
}

void OscParameterSyncApp::mouseDragged(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void OscParameterSyncApp::mousePressed(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void OscParameterSyncApp::mouseReleased(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void OscParameterSyncApp::mouseScrolled(int x, int y, float scrollX, float scrollY) {
    (void)x; (void)y; (void)scrollX; (void)scrollY;
}

void OscParameterSyncApp::windowResized(int w, int h) {
    (void)w; (void)h;
}

extern "C" ofBaseApp* ofCreateApp() {
    return new OscParameterSyncApp();
}
