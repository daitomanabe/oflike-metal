#pragma once

// 11_events - Event Handling Demonstration
//
// Demonstrates ofBaseApp event handling with:
// - Mouse events (moved, dragged, pressed, released, scrolled)
// - Keyboard events (keyPressed, keyReleased)
// - Window events (windowResized, dragEvent)
// - Event state queries (ofGetMouseX, ofGetMousePressed, ofGetKeyPressed)
// - Visual feedback for all events
// - Event logging
// - Mouse trail visualization
// - Keyboard input display
//
// Controls:
// - Mouse: Move, drag, click, scroll
// - Keyboard: Type any keys
// - C: Clear event log
// - T: Toggle mouse trail
// - L: Toggle event logging
// - R: Reset demo
// - Drag files onto window to test dragEvent

#include <oflike/ofApp.h>
#include <oflike/graphics/ofGraphics.h>
#include <oflike/graphics/ofTrueTypeFont.h>
#include <oflike/types/ofColor.h>
#include <oflike/math/ofVec2f.h>
#include <vector>
#include <string>

struct MouseTrailPoint {
    oflike::ofVec2f position;
    float time;
    oflike::ofColor color;
};

struct EventLogEntry {
    std::string message;
    float time;
    oflike::ofColor color;
};

class EventsApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;

    // Mouse events
    void mouseMoved(int x, int y) override;
    void mouseDragged(int x, int y, int button) override;
    void mousePressed(int x, int y, int button) override;
    void mouseReleased(int x, int y, int button) override;
    void mouseScrolled(int x, int y, float scrollX, float scrollY) override;
    void mouseEntered(int x, int y) override;
    void mouseExited(int x, int y) override;

    // Keyboard events
    void keyPressed(int key) override;
    void keyReleased(int key) override;

    // Window events
    void windowResized(int w, int h) override;
    void dragEvent(ofDragInfo dragInfo) override;

private:
    void drawMouseInfo();
    void drawKeyboardInfo();
    void drawEventLog();
    void drawMouseTrail();
    void drawClickEffect();
    void drawScrollIndicator();
    void addLogEntry(const std::string& message, const oflike::ofColor& color);
    void clearOldTrailPoints();
    void clearOldLogEntries();

    // Visual state
    std::vector<MouseTrailPoint> mouseTrail_;
    std::vector<EventLogEntry> eventLog_;

    // Mouse state
    oflike::ofVec2f mousePos_;
    oflike::ofVec2f prevMousePos_;
    bool mouseDown_[3] = {false, false, false};  // Left, Middle, Right
    float mouseDownTime_[3] = {0.0f, 0.0f, 0.0f};
    oflike::ofVec2f mouseDownPos_[3];
    float scrollAmount_ = 0.0f;
    float scrollDecay_ = 0.0f;

    // Keyboard state
    std::vector<int> pressedKeys_;
    std::string lastKeyPressed_;
    float keyPressTime_ = 0.0f;

    // Settings
    bool showTrail_ = true;
    bool logEvents_ = true;
    float currentTime_ = 0.0f;

    // Font
    ofTrueTypeFont font_;
    ofTrueTypeFont largeFont_;

    // Colors
    oflike::ofColor bgColor_;
    oflike::ofColor leftButtonColor_;
    oflike::ofColor middleButtonColor_;
    oflike::ofColor rightButtonColor_;
};
